#!/usr/bin/env python3
# Copyright (C) 2026 Telechips Inc.
# SPDX-License-Identifier: LGPL-3.0-only

"""Check DEB rule/control contents and lifecycle behavior without root or hardware."""
import os
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

SOURCE = Path(__file__).resolve().parents[1]


class UdevPackagingTests(unittest.TestCase):
    def test_deb_contains_rule_and_executable_controls(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            cmake = (SOURCE / "CMakeLists.txt").read_text()
            start = cmake.index("    install(FILES deploy/linux/70-topst-d3.rules")
            end = cmake.index("    set(CPACK_GENERATOR DEB)", start)
            packaging = cmake[start:end].replace("deploy/linux/", str(SOURCE / "deploy/linux") + "/")
            packaging = packaging.replace("${CMAKE_CURRENT_SOURCE_DIR}/", "")
            deps = re.search(r'set\(CPACK_DEBIAN_PACKAGE_DEPENDS "[^"\n]+"\)', cmake).group()
            (work / "CMakeLists.txt").write_text(
                "cmake_minimum_required(VERSION 3.16)\nproject(UdevPackageCheck NONE)\n"
                + packaging + "\nset(CPACK_GENERATOR DEB)\n"
                "set(CPACK_PACKAGE_NAME topst-udev-check)\n"
                "set(CPACK_PACKAGE_VERSION 0.0.1)\n"
                "set(CPACK_PACKAGE_CONTACT test)\n"
                + deps + "\ninclude(CPack)\n")
            self.run_command(["cmake", "-S", str(work), "-B", str(work / "build")])
            self.run_command(["cpack", "--config", str(work / "build/CPackConfig.cmake"), "-B", str(work / "out")])
            deb = next((work / "out").glob("*.deb"))
            self.run_command(["dpkg-deb", "-x", str(deb), str(work / "payload")])
            self.run_command(["dpkg-deb", "-e", str(deb), str(work / "control")])
            rule = work / "payload/usr/lib/udev/rules.d/70-topst-d3.rules"
            self.assertEqual(rule.read_bytes(), (SOURCE / "deploy/linux/70-topst-d3.rules").read_bytes())
            depends = self.run_command(["dpkg-deb", "-f", str(deb), "Depends"])
            self.assertIn("pkexec | policykit-1", depends)
            self.assertIn("udev", depends)
            self.assertFalse((work / "control/conffiles").exists())
            for name in ["postinst", "postrm"]:
                script = work / "control" / name
                self.assertTrue(os.access(script, os.X_OK))
                self.assertEqual(script.read_bytes(), (SOURCE / "deploy/linux" / name).read_bytes())
                self.run_command(["sh", "-n", str(script)])

    def test_cleanup_removes_user_acl_and_preserves_group_acl(self):
        import shutil
        if not shutil.which("getfacl") or not shutil.which("setfacl"):
            self.skipTest("acl tools are required for the real ACL cleanup check")
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            device = work / "devices/1-1"
            device.mkdir(parents=True)
            (device / "idVendor").write_text("140e\n")
            (device / "idProduct").write_text("b201\n")
            node = work / "node"
            node.touch()
            self.run_command(["setfacl", "-m", "u:12345:rw,g:12346:r", str(node)])
            before = self.run_command(["getfacl", "-ncp", str(node)])
            commands = work / "bin"
            commands.mkdir()
            udev = commands / "udevadm"
            udev.write_text("#!/bin/sh\nif [ \"$1\" = info ]; then\n"
                            "  printf '%s\\n' 'DEVNAME=" + str(node) + "' "
                            "'TOPST_IMAGER_UACCESS=1' 'CURRENT_TAGS=:seat:'\nfi\n")
            udev.chmod(0o755)
            text = (SOURCE / "deploy/linux/postrm").read_text()
            text = text.replace("/run/udev", str(work))
            text = text.replace("/sys/bus/usb/devices", str(work / "devices"))
            text = text.replace("/dev/bus/usb/[0-9][0-9][0-9]/[0-9][0-9][0-9]", str(node))
            text = text.replace('[ -c "$node" ]', '[ -f "$node" ]')
            script = work / "postrm"
            script.write_text(text)
            self.run_command(["sh", str(script), "remove"],
                             env=dict(os.environ, PATH=str(commands) + ":" + os.environ['PATH']))
            after = self.run_command(["getfacl", "-ncp", str(node)])
            self.assertIn("user:12345:rw-", before)
            self.assertNotIn("user:12345:", after)
            for entry in ["user::", "group::", "group:12346:", "mask::", "other::"]:
                previous = next(line for line in before.splitlines() if line.startswith(entry))
                self.assertIn(previous, after)
            # A later purge must preserve access granted independently after removal.
            self.run_command(["setfacl", "-m", "u:12347:rw", str(node)])
            after_admin_grant = self.run_command(["getfacl", "-ncp", str(node)])
            self.run_command(["sh", str(script), "purge"],
                             env=dict(os.environ, PATH=str(commands) + ":" + os.environ['PATH']))
            self.assertEqual(self.run_command(["getfacl", "-ncp", str(node)]), after_admin_grant)

    @staticmethod
    def run_command(args, **kwargs):
        result = subprocess.run(args, capture_output=True, text=True, **kwargs)
        if result.returncode:
            raise AssertionError(str(args) + "\n" + result.stdout + result.stderr)
        return result.stdout

    def test_lifecycle_and_admin_rule_preservation(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            devices = work / "devices"
            device = devices / "1-1"
            device.mkdir(parents=True)
            (device / "idVendor").write_text("140e\n")
            (device / "idProduct").write_text("b201\n")
            unrelated = devices / "1-2"
            unrelated.mkdir()
            (unrelated / "idVendor").write_text("1234\n")
            (unrelated / "idProduct").write_text("b201\n")
            commands = work / "bin"
            commands.mkdir()
            calls = work / "calls"
            stub = r"""#!/usr/bin/env python3
import json, os, sys
from pathlib import Path
name = Path(sys.argv[0]).name
with open(os.environ['CALLS'], 'a') as out:
    out.write(json.dumps([name] + sys.argv[1:]) + '\n')
if name == 'udevadm' and sys.argv[1] == 'info':
    print('DEVNAME=/dev/null')
    if os.environ.get('MANAGED', 'yes') == 'yes':
        print('TOPST_IMAGER_UACCESS=1')
    if os.environ.get('TAGS') != 'unavailable':
        print('CURRENT_TAGS=' + os.environ.get('TAGS', ':seat:'))
elif name == 'getfacl':
    print('user::rw-\nuser:1000:rw-\ngroup::rw-\ngroup:100:r--\nmask::rw-\nother::r--')
elif name == 'setfacl':
    assert os.path.samefile('/proc/self/fd/3', '/dev/null')
"""
            for name in ["udevadm", "getfacl", "setfacl"]:
                p = commands / name
                p.write_text(stub)
                p.chmod(0o755)
            env = dict(os.environ, PATH=str(commands) + ":" + os.environ['PATH'], CALLS=str(calls))
            import json
            def run_script(name, action, **options):
                calls.write_text('')
                text = (SOURCE / 'deploy/linux' / name).read_text()
                # Isolate discovery paths; use a harmless real character device for FD pinning.
                text = text.replace('/run/udev', str(work))
                text = text.replace('/sys/bus/usb/devices', str(devices))
                text = text.replace('/dev/bus/usb/[0-9][0-9][0-9]/[0-9][0-9][0-9]', '/dev/null')
                p = work / name
                p.write_text(text)
                self.run_command(['sh', str(p), action], env=dict(env, **options))
                return [json.loads(line) for line in calls.read_text().splitlines()]
            for action in ['configure', 'abort-upgrade', 'abort-remove']:
                result = run_script('postinst', action)
                self.assertTrue(any(c[0:2] == ['udevadm', 'trigger'] for c in result))
            for action in ['remove', 'disappear']:
                result = run_script('postrm', action)
                self.assertEqual([c[1:] for c in result if c[0] == 'setfacl'],
                                 [['--no-mask', '--remove=u:1000', '/proc/self/fd/3']])
                self.assertFalse(any(str(unrelated) in arg for c in result for arg in c))
            self.assertEqual(run_script('postrm', 'purge'), [])
            self.assertEqual(run_script('postrm', 'upgrade'), [])
            self.assertEqual(run_script('postrm', 'abort-upgrade'), [])
            for options in [dict(TAGS=':seat:uaccess:'), dict(MANAGED='no'), dict(TAGS='unavailable')]:
                result = run_script('postrm', 'remove', **options)
                self.assertFalse(any(c[0] == 'setfacl' for c in result))


if __name__ == '__main__':
    unittest.main()
