"""Publish a file to Home Assistant /local via the Proxmox host (qm guest exec 100).

Long files are sent in 3000-byte base64 chunks (Windows ssh command-line limit ~32k).
"""
import base64, os, shlex, subprocess, sys

CHUNK = 3000


def _key_args(key: str | None):
    """Use an explicit key if it exists (~/.ssh/labpanel on the laptop), else the default identity."""
    if key is None:
        key = "~/.ssh/labpanel"
    key = os.path.expanduser(key)
    return ["-i", key] if os.path.exists(key) else []


def _ssh(cmd: str, host: str, key: str | None = None):
    return subprocess.run(["ssh", *_key_args(key), "-o", "BatchMode=yes", "-o", "ConnectTimeout=8",
                           f"root@{host}", cmd],
                          capture_output=True, text=True, timeout=60)


def _guest_sh(script: str, host: str, vmid: int, key: str | None):
    cmd = f"qm guest exec {vmid} -- /bin/sh -c {shlex.quote(script)}"
    r = _ssh(cmd, host, key)
    ok = '"exitcode" : 0' in r.stdout.replace("\n", "")
    return ok, r.stdout.strip()[-200:], r.stderr.strip()[-200:]


def publish(local_path: str, ha_path: str, host: str = "pve.local", vmid: int = 100, key: str | None = None):
    raw = open(local_path, "rb").read()
    ok, out, err = _guest_sh(f"mkdir -p $(dirname {ha_path})", host, vmid, key)
    if not ok:
        return False, out, err
    tmp = ha_path + ".part"
    ok, out, err = _guest_sh(f": > {tmp}", host, vmid, key)
    for i in range(0, len(raw), CHUNK):
        b = base64.b64encode(raw[i:i + CHUNK]).decode()
        ok, out, err = _guest_sh(f"printf %s {b} | base64 -d >> {tmp}", host, vmid, key)
        if not ok:
            return False, out, err
    ok, out, err = _guest_sh(f"mv {tmp} {ha_path}", host, vmid, key)
    return ok, out, err


if __name__ == "__main__":
    ok, out, err = publish(sys.argv[1], sys.argv[2])
    print("ok" if ok else "FAIL", out, err)
