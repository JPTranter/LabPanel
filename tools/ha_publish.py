"""Publish a small file to Home Assistant /local via the Proxmox host (qm guest exec 100)."""
import base64, shlex, subprocess, sys


def publish(local_path: str, ha_path: str, host: str = "pve.local", vmid: int = 100, key: str = "~/.ssh/labpanel"):
    data = base64.b64encode(open(local_path, "rb").read()).decode()
    inner = f"mkdir -p $(dirname {ha_path}) && printf %s {data} | base64 -d > {ha_path}"
    cmd = f"qm guest exec {vmid} -- /bin/sh -c {shlex.quote(inner)}"
    r = subprocess.run(["ssh", "-i", key, "-o", "BatchMode=yes", "-o", "ConnectTimeout=8", f"root@{host}", cmd],
                       capture_output=True, text=True, timeout=60)
    ok = '"exitcode" : 0' in r.stdout.replace("\n", "")
    return ok, r.stdout.strip()[-200:], r.stderr.strip()[-200:]


if __name__ == "__main__":
    ok, out, err = publish(sys.argv[1], sys.argv[2])
    print("ok" if ok else "FAIL", out, err)
