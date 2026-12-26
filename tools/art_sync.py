"""Sync the NAS LabPanel art folder to the panel's cache on Home Assistant.

The panel's SD card gets its pictures over HTTP from HA /local/labpanel/cache/:
  - index.txt: one line per picture  "<name> <size>"   (name = e.g. 2026-12-25_flying_cars)
  - <name>.jpg: the 320x172 JPEG (the *_320.jpg file from the NAS)
The panel compares index.txt with its SD card and downloads only missing or changed files.

Run on the always-on feed host (needs smbclient + /etc/labpanel-smb.cred): daily and at boot.
Only a few new files are published per run (each 20 kB file costs ~7 qm guest-exec calls).
"""
import os
import re
import subprocess
import sys


def _env(key, default=None):
    """Value from the environment, else ~/.labpanel.env or /etc/labpanel.env."""
    v = os.environ.get(key)
    if v:
        return v
    for p in ("/etc/labpanel.env", os.path.expanduser("~/.labpanel.env")):
        if os.path.exists(p):
            for line in open(p, encoding="utf-8", errors="ignore"):
                m = re.match(r"\s*" + re.escape(key) + r"\s*=\s*(.+?)\s*$", line)
                if m:
                    return m.group(1).strip().strip('"').strip("'")
    return default

HERE = os.path.dirname(os.path.abspath(__file__))
CACHE = _env("LABPANEL_ART_CACHE", "/opt/labpanel/artcache")
SMB_CRED = _env("LABPANEL_SMB_CRED", "/etc/labpanel-smb.cred")
SMB_SHARE = _env("LABPANEL_SMB_SHARE", "//nas/photo")
SMB_FOLDER = _env("LABPANEL_SMB_FOLDER", "LabPanel")
HA_DIR = _env("LABPANEL_HA_CACHE", "/mnt/data/supervisor/homeassistant/www/labpanel/cache")
MAX_NEW_PER_RUN = 6

# smbclient ls line: "  2026-12-25_flying_cars_320.jpg      A    19129  Fri Dec 25 18:40:16 2026"
LINE = re.compile(r"^\s*(\S+)\s+[AN]\s+(\d+)\s+\S+\s+\S+\s+\d+\s+[\d:]+\s+\d{4}\s*$")


def smb(args, timeout=120):
    return subprocess.run(["smbclient", "-A", SMB_CRED, SMB_SHARE, "-c", args],
                          capture_output=True, text=True, timeout=timeout)


def nas_list():
    r = smb(f'cd {SMB_FOLDER}; ls *_320.jpg')
    out = []
    for line in (r.stdout or "").splitlines():
        m = LINE.match(line)
        if m:
            out.append((m.group(1), int(m.group(2))))
    return sorted(out)


def main():
    os.makedirs(CACHE, exist_ok=True)
    sys.path.insert(0, HERE)
    from ha_publish import publish

    files = nas_list()
    if not files:
        print("no files listed on NAS (smbclient failed?)")
        return 1

    published = 0
    index = []
    for nas_name, size in files:
        dest = nas_name[:-len("_320.jpg")] + ".jpg" if nas_name.endswith("_320.jpg") else nas_name
        local = os.path.join(CACHE, dest)
        have = os.path.exists(local) and os.path.getsize(local) == size
        if not have:
            if published >= MAX_NEW_PER_RUN:
                # over the per-run budget: keep the old local copy out of the index if missing
                if not os.path.exists(local):
                    continue
            else:
                tmp = local + ".part"
                r = smb(f'cd {SMB_FOLDER}; get "{nas_name}" "{tmp}"')
                if r.returncode != 0 or not os.path.exists(tmp) or os.path.getsize(tmp) != size:
                    print("get failed:", nas_name, (r.stderr or "").strip()[-120:])
                    if os.path.exists(tmp):
                        os.remove(tmp)
                    continue
                os.replace(tmp, local)
                ok, out, err = publish(local, f"{HA_DIR}/{dest}")
                print("publish", dest, "ok" if ok else f"FAIL {out} {err}")
                if not ok:
                    os.remove(local)      # retry next run
                    continue
                published += 1
        index.append(f"{dest[:-4]} {size}")

    idx_local = os.path.join(CACHE, "index.txt")
    with open(idx_local, "w") as f:
        f.write("\n".join(index) + "\n")
    ok, out, err = publish(idx_local, f"{HA_DIR}/index.txt")
    print(f"index {len(index)} entries publish", "ok" if ok else f"FAIL {out} {err}", f"(new files: {published})")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
