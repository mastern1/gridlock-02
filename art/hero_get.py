# hero_get.py FOLDER: fetches what art/hero.sh needs, if it is not there yet. From the MakeHuman pack (280 MB) only the few files we use, by reading its
# table of contents over the network. Licence of the pack: CC0, https://static.makehumancommunity.org/about/license.html
import hashlib, io, os, re, sys, urllib.request, zipfile
D = sys.argv[1]; UA = {"User-Agent": "asset-fetch/1.0"}
MPFB = "c075b3e9b94b8e5556a5f03f4653602d02ea306de08126e8f55ed6dee28a2dad"; ADDON = "https://extensions.blender.org/download/sha256:%s/add-on-mpfb-v2.0.18.zip" % MPFB
PACK = "https://files1.makehumancommunity.org/asset_packs/makehuman_system_assets/makehuman_system_assets_cc0.zip"
WANT = re.compile(r"^(skins/young_caucasian_male2/|eyebrows/eyebrow001/|eyes/materials/brown|eyes/low-poly/.*(obj|mhclo|mhmat)$)")
def put(z, i, root):
    o = os.path.normpath(os.path.join(root, i.filename)); assert o.startswith(os.path.normpath(root)+os.sep); os.makedirs(os.path.dirname(o), exist_ok=True); open(o, "wb").write(z.read(i))
ext = D+"/bl/extensions/user_default/mpfb"
if not os.path.exists(ext+"/blender_manifest.toml"):
    b = urllib.request.urlopen(urllib.request.Request(ADDON, headers=UA), timeout=300).read(); assert hashlib.sha256(b).hexdigest() == MPFB, "the add-on is not the one we know"
    z = zipfile.ZipFile(io.BytesIO(b)); [put(z, i, ext) for i in z.infolist() if not i.is_dir()]; print("MPFB fetched")
class Far(io.RawIOBase):                                       # a file on a server, read piece by piece
    def __init__(s): s.p = 0; s.n = int(urllib.request.urlopen(urllib.request.Request(PACK, headers=UA, method="HEAD"), timeout=60).headers["Content-Length"])
    def seekable(s): return True
    def readable(s): return True
    def tell(s): return s.p
    def seek(s, o, w=0): s.p = o if w == 0 else s.p+o if w == 1 else s.n+o; return s.p
    def read(s, k=-1):
        k = s.n-s.p if k < 0 else min(k, s.n-s.p)
        if not k: return b""
        d = urllib.request.urlopen(urllib.request.Request(PACK, headers={**UA, "Range": "bytes=%d-%d" % (s.p, s.p+k-1)}), timeout=120).read(); s.p += len(d); return d
need = ["skins/young_caucasian_male2/young_lightskinned_male_diffuse2.png", "eyebrows/eyebrow001/eyebrow001.mhclo", "eyes/materials/brown_eye.png", "eyes/low-poly/low-poly.obj"]
if not all(os.path.exists(D+"/pack/"+n) for n in need):
    z = zipfile.ZipFile(Far()); [put(z, i, D+"/pack") for i in z.infolist() if WANT.search(i.filename) and not i.is_dir()]; print("MakeHuman parts fetched")
