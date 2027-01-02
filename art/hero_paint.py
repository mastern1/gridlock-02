#!/usr/bin/env python3
# Paints the main character and writes what the game reads:  python3 art/hero_paint.py hero.npz DATA    (both from art/hero.py; needs numpy, scipy, Pillow)
#   assets/surfaces/17_hero_head ... 20_hero_things: _c colour x 0.4 (sRGB), _n slope against the model's own normal, blue: roughness
#   assets/models/hero.man: two levels of detail, with bones and with the fingers bent. Layout: see write() here and characters/hero.cpp.
import sys, os, struct
import numpy as np
from scipy import ndimage as nd
from PIL import Image, ImageDraw, ImageFont
Z = np.load(sys.argv[1]); DATA = sys.argv[2]; ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."); N = 1024; HEM = .765; NAMES = ["head", "jeans", "shirt", "things"]
names = [str(n) for n in Z["names"]]; layer = dict(zip(names, Z["layer"])); J = dict(zip("pelvis chest neck head sh_l el_l ha_l sh_r el_r ha_r hip_l kn_l an_l hip_r kn_r an_r toe_l toe_r palm_l palm_r".split(), Z["joints"]))
get = lambda n, l: {k.split("/")[2]: Z[k] for k in Z.files if k.startswith("%s/%s/" % (n, l))}
lin = lambda c: np.where(c <= .04045, c/12.92, ((c+.055)/1.055)**2.4); srgb = lambda c: np.where(c <= .0031308, c*12.92, 1.055*np.clip(c, 1e-9, 1)**(1/2.4)-.055)
hexc = lambda h: lin(np.array([h >> 16 & 255, h >> 8 & 255, h & 255])/255.); sm = lambda a, b, x: (lambda t: t*t*(3-2*t))(np.clip((np.asarray(x, float)-a)/(b-a), 0, 1)); unit = lambda v: v/np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
rng = np.random.default_rng(2002)
def noise(size, seed=0):                                       # smooth, seamless, 0..1
    r = np.random.default_rng(seed).random((N, N)); a = nd.gaussian_filter(r, size, mode="wrap"); a -= a.mean(); return np.clip(.5+a/a.std()*.22, 0, 1)
def pic(path): return lin(np.asarray(Image.open(path).convert("RGB"), np.float32)/255)
def sample(im, uv, wrap=False):                                # uv with y up
    h, w = im.shape[:2]; x = uv[..., 0]*w-.5; y = (1-uv[..., 1])*h-.5; m = "wrap" if wrap else "nearest"
    return np.stack([nd.map_coordinates(im[..., k], [y, x], order=1, mode="grid-wrap" if wrap else m) for k in range(im.shape[2])], -1)
def raster(tri, uv, attrs):                                    # attributes of the corners spread over the picture; returns them and the mask
    out = [np.zeros((N, N, a.shape[-1]), np.float32) for a in attrs]; mask = np.zeros((N, N), bool); P = np.stack([uv[..., 0]*N-.5, (1-uv[..., 1])*N-.5], -1)
    lo = np.clip(np.floor(P.min(1)).astype(int), 0, N-1); hi = np.clip(np.ceil(P.max(1)).astype(int), 0, N-1)
    for i in range(len(P)):
        a, b, c = P[i]; d = (b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1])
        if abs(d) < 1e-9: continue
        x0, y0 = lo[i]; x1, y1 = hi[i]; X = np.arange(x0, x1+1)[None]; Y = np.arange(y0, y1+1)[:, None]
        u = ((X-a[0])*(c[1]-a[1])-(c[0]-a[0])*(Y-a[1]))/d; v = ((b[0]-a[0])*(Y-a[1])-(X-a[0])*(b[1]-a[1]))/d; k = (u > -.02) & (v > -.02) & (u+v < 1.02)
        if not k.any(): continue
        w = np.stack([1-u-v, u, v], -1)[k]; yy, xx = np.nonzero(k); mask[yy+y0, xx+x0] = True
        for o, at in zip(out, attrs): o[yy+y0, xx+x0] = w@at[i]
    return out, mask
def spread(im, mask):                                          # colours run on past the edge of every island
    ix = nd.distance_transform_edt(~mask, return_distances=False, return_indices=True); return im[ix[0], ix[1]]

C = np.zeros((4, N, N, 3), np.float32); S = np.zeros((4, N, N, 2), np.float32); RO = np.full((4, N, N), .9, np.float32); M = np.zeros((4, N, N), bool); JE, JS = pic(ROOT+"/assets/surfaces/14_denim_fabric_c.jpg")*2.5, pic(ROOT+"/assets/surfaces/15_jogging_melange_c.jpg")*2.5
skin = pic(DATA+"/skins/young_caucasian_male2/young_lightskinned_male_diffuse2.png"); TONE = hexc(0xb67f5a)
tone = TONE/np.median(skin[int(.42*len(skin)):int(.5*len(skin)), int(.1*len(skin)):int(.2*len(skin))].reshape(-1, 3), 0)*1.02

def slope(h, scale): return np.stack([-(np.roll(h, -1, 1)-np.roll(h, 1, 1)), (np.roll(h, -1, 0)-np.roll(h, 1, 0))], -1)*scale   # from a height picture
def lines(d, at, w): return np.clip(1.3-np.abs(d-at)/w, 0, 1)
for name in names:
    if layer[name] < 0 or name.endswith("R"): continue
    L = layer[name]; h = get(name, "high"); lo = get(name, "0"); t = h["tri"]; at = [h["co"][t], h["no"][t], h["M"], h["ao"][t][..., None]]
    if "R1" in h: at.append(np.dstack([h["R1"], h["R2"][..., 1:], h["R2"][..., :1]]))
    if "panel" in h: at.append(np.repeat(h["panel"][:, None, None], 3, 1).astype(np.float32))
    r, m = raster(t, h["UV"], at); pos, nor, uvm, ao = r[:4]; nor = unit(nor); ao = ao[..., 0]; pan = np.round(r[-1][..., 0]) if "panel" in h else None; rest = r[4][..., :3] if "R1" in h else pos; band = r[4][..., 3] if "R1" in h else None
    # the fine surface against the coarse one that the game draws
    lt = lo["tri"]; p = lo["co"][lt]; u = lo["UV"]; e1, e2 = p[:, 1]-p[:, 0], p[:, 2]-p[:, 0]; d1, d2 = u[:, 1]-u[:, 0], u[:, 2]-u[:, 0]; det = d1[:, 0]*d2[:, 1]-d2[:, 0]*d1[:, 1]; det = np.where(abs(det) < 1e-12, 1e-12, det)[:, None]
    T = unit((e1*d2[:, 1:]-e2*d1[:, 1:])/det); B = unit((e2*d1[:, :1]-e1*d2[:, :1])/det); rep = lambda a: np.repeat(a[:, None], 3, 1); (ln, tt, bb), lm = raster(lt, u, [lo["no"][lt], rep(T), rep(B)]); ln = unit(ln); f = np.maximum((nor*ln).sum(-1), .25)
    tt = unit(tt-ln*(tt*ln).sum(-1, keepdims=True)); bb = unit(bb-ln*(bb*ln).sum(-1, keepdims=True)); s = np.stack([(nor*tt).sum(-1)/f, (nor*bb).sum(-1)/f], -1); s[~(lm & m)] = 0; s = np.clip(s, -.95, .95)
    def folds(seed, along, across, amount):                   # along, across: metres; amount: picture of how strong
        g = np.random.default_rng(seed).normal(size=(64, 64)).astype(np.float32); u, v = along, across; f = lambda a, b: nd.map_coordinates(g, [a % 64, b % 64], order=3, mode="grid-wrap"); k = f(u, v)+.5*f(u*2.1+9, v*2.1+3); k = 1-np.abs(k)*1.2; return nd.gaussian_filter(np.clip(k, -1, 1), 1.2)*amount
    x, y, z = pos[..., 0], pos[..., 1], pos[..., 2]; ro = np.full((N, N), .92); shade = .38+.62*np.clip(ao, 0, 1)**1.1; ppm = 1
    if pan is not None:
        k = np.linalg.norm(h["UV"][:, 1]-h["UV"][:, 0], axis=1)/np.maximum(np.linalg.norm(h["M"][:, 1]-h["M"][:, 0], axis=1), 1e-9); ppm = np.median(k)*N; d = np.zeros((N, N))
        for q in np.unique(pan[m]): i = m & (pan == q); d += nd.distance_transform_edt(np.pad(i, 1))[1:-1, 1:-1]*i
        d /= ppm                                               # metres to the next seam or hem
    if name == "jeans":
        ph = sample(JE, uvm/.62, True); left = np.abs(x); base = hexc(0x33456a)*1.12*ph**.9; n1, n2 = noise(14, 1), noise(3, 2); front = sm(.02, -.03, y-.0); side = np.exp(-((left-.115)/.055)**2)
        wear = front*side*(np.exp(-((z-.70)/.14)**2)*.8+np.exp(-((z-.49)/.07)**2)*1.0)+.55*sm(.03, .08, y)*np.exp(-((z-.88)/.09)**2)*side+.35*sm(.14, .03, z)*sm(.03, .07, y); wear = np.clip(wear*(.45+.9*n1)+.10*(n2-.5), 0, 1)
        crest = np.clip((nd.gaussian_filter(np.where(m, ao, .8), 1.5)-nd.gaussian_filter(np.where(m, ao, .8), 14))*4, -.5, .6); wear = np.clip(wear+.35*np.clip(crest, 0, 1), 0, 1)
        col = base*(1-wear[..., None])+(hexc(0x8ea0b8)*.72*(.55+.45*ph))*wear[..., None]; rz = rest[..., 2]; side_ = np.sign(rest[..., 0]); kn = np.stack([np.interp(rz, [J["an_l"][2], J["kn_l"][2], J["hip_l"][2]], [J["an_l"][i], J["kn_l"][i], J["hip_l"][i]]) for i in (0, 1)], -1); ang = np.arctan2(rest[..., 1]-kn[..., 1], rest[..., 0]*side_-kn[..., 0]); rad = np.hypot(rest[..., 1]-kn[..., 1], rest[..., 0]*side_-kn[..., 0])
        out_ = ang*rad; inn = (np.pi-np.abs(ang))*rad*np.sign(ang); hz = rz-.034                     # distance from the outer seam, the inner seam and the hem, on the uncrumpled cloth
        d = np.minimum(np.minimum(np.abs(out_), np.where(rz < .80, np.abs(inn), 1)), np.where(rz < .80, 1, np.abs(rest[..., 0]))); hd = np.abs(hz); run = rz; dash = np.sin(run*2*np.pi/.0042) > -.35; dh = np.sin(ang*rad*2*np.pi/.0042) > -.35
        th = np.maximum(np.maximum(lines(out_, -.0045, .0010), lines(out_, -.0105, .0010))*dash, lines(hd, .017, .0011)*dh); pk = .5+.5*np.sin(run*2*np.pi/.017+n1*9); ph_ = .5+.5*np.sin(ang*rad*2*np.pi/.013+n1*9); roll = sm(.021, .017, hz)
        col = col*(1-.50*lines(d, .0, .0022)-.18*lines(d, .008, .006)*pk-.22*roll*ph_-.4*lines(hz, .0195, .0015))[..., None]; col = col*(1-.8*th[..., None])+hexc(0xb98f55)*.8*th[..., None]
        q = rest; lie = folds(34, ang*1.1, rz/.040+np.abs(ang)*.8, .75*np.exp(-((rz-.47)/.07)**2)*sm(.3, 1.2, np.abs(ang+1.57))+.9*sm(.24, .10, rz)*sm(.05, .07, rz)+.6*np.exp(-((rz-.80)/.06)**2))+folds(35, rz/.20, ang*rad/.045+rz*3, .35); s = s+slope(lie, 1.2); col *= np.clip(1+.17*lie, .7, 1.2)[..., None]
        fray = sm(.004, .0, hz)*n2; col = col*(1-fray[..., None])+hexc(0xaab4c4)*fray[..., None]*.8; dirt = sm(.12, .02, z)*noise(9, 3); col *= (1-.30*dirt)[..., None]*np.array([1, .97, .9])**dirt[..., None]; s = s+slope(nd.gaussian_filter(-lines(d, .0, .003)-.35*lines(d, .009, .006)*pk-.4*lines(hz, .0195, .002)+.35*roll*ph_, .6), .30); ro[:] = .9
    elif name in ("tee", "sleeves"):
        ph = sample(JS, uvm/.30, True)
        if name == "tee":
            col = hexc(0x155663)*1.05*ph**.8; im = Image.new("RGBA", (1040, 640), (0, 0, 0, 0)); g = ImageDraw.Draw(im); g.rounded_rectangle((8, 8, 1031, 631), 46, fill=(240, 178, 30, 255)); c = 1024/16
            for r_ in (0, 1):
                for i in range(16):
                    for y0 in (30, 538):
                        if (i+r_) % 2 == 0: g.rectangle((8+i*c, y0+r_*32, 8+(i+1)*c, y0+r_*32+31), fill=(18, 18, 20, 255))
            ft = ImageFont.truetype([ROOT+"/assets/fonts/"+q for q in sorted(os.listdir(ROOT+"/assets/fonts")) if "anton" in q.lower() or "impact" in q.lower() or "bebas" in q.lower()][0], 350); bx = g.textbbox((0, 0), "NYC", font=ft); g.text((520-(bx[0]+bx[2])/2, 319-(bx[1]+bx[3])/2), "NYC", font=ft, fill=(176, 30, 20, 255), stroke_width=9, stroke_fill=(18, 18, 20, 255))
            im = np.asarray(im, np.float32)/255; pu = np.stack([(.140-rest[..., 0])/.28, (rest[..., 2]-1.125)/.172], -1); inside = (pu > 0).all(-1) & (pu < 1).all(-1) & (rest[..., 1] > .02); q = sample(np.dstack([lin(im[..., :3]), im[..., 3]]), np.clip(pu, 0, 1)); worn = sm(.30, .42, noise(1.6, 5)*.5+noise(7, 6)*.5); a = q[..., 3]*inside*(.72+.28*worn); col = col*(1-a[..., None])+q[..., :3]*.9*a[..., None]; ro = np.where(a > .4, .6, ro)
            ring = sm(.06, .12, band); rib = np.sin(np.arctan2(rest[..., 0], -(rest[..., 1]+.018))*60); col *= (1-ring*(.10+.26*(rib > 0))-.45*lines(band, .06, .05)-.12*lines(band, .95, .10))[..., None]; s = s+slope(nd.gaussian_filter(rib*ring*.5+ring*1.6, .6), .16)
        else:
            col = hexc(0x8d887c)*ph; w = np.minimum(np.linalg.norm(pos-J["ha_l"], axis=-1), np.linalg.norm(pos-J["ha_r"], axis=-1)); cuff = sm(.050, .046, w); rib = np.sin(uvm[..., 0]*2*np.pi/.0050); col *= (1-.13*cuff*(rib > 0))[..., None]; s = s+slope(rib*cuff, .14); col *= (1-.25*np.exp(-((w-.049)/.0025)**2))[..., None]
        rz = rest[..., 2]; n1 = noise(9, 21)
        q = rest; lie = folds(31, q[..., 2]/.16+q[..., 0]*2, (np.arctan2(q[..., 0], -q[..., 1])*.16)/.034+q[..., 2]*4, .55*sm(1.30, 1.05, q[..., 2])+.25)+folds(32, (np.abs(q[..., 0])+q[..., 2])/.13, (q[..., 2]-np.abs(q[..., 0])*1.0)/.030, .6*np.exp(-((q[..., 2]-1.24)/.09)**2)*sm(.04, .15, np.abs(q[..., 0]))) if name == "tee" else folds(33, (np.abs(q[..., 0])-q[..., 2])*0+np.arctan2(q[..., 1], np.abs(q[..., 0])-.4)*1.2, (np.abs(q[..., 0])*.56-q[..., 2]*.83)/.022, .8+0*x)
        lie = nd.gaussian_filter(lie, .8); s = s+slope(lie, 1.1); col *= np.clip(1+.09*lie, .8, 1.1)[..., None]
        if name == "tee": arm = np.abs(rest[..., 0]) > .235; hz = np.where(arm, d*1., rz-HEM); seam = np.where(~arm & (rz < 1.30), np.abs(rest[..., 1]-.012), 1)
        else: hz = np.ones((N, N)); seam = np.ones((N, N))
        dash = np.sin((np.abs(rest[..., 0])+np.abs(rest[..., 1]))*2*np.pi/.0045) > -.2; col *= (1-.35*lines(hz, 0, .0018)-.30*dash*np.maximum(lines(hz, .019, .0011), lines(hz, .0225, .0011))-.10*lines(hz, .020, .005)-.35*lines(seam, 0, .0020))[..., None]; s = s+slope(nd.gaussian_filter(-lines(seam, 0, .0025)-.5*lines(hz, .0207, .003), .6), .25)
    elif name in ("head", "hands"):
        col = sample(skin, uvm)*tone; g_ = (col@np.array([.25, .66, .09]))[..., None]; col = g_+(col-g_)*.86; L0 = col@np.array([.25, .66, .09]); L1 = nd.gaussian_filter(np.where(m, L0, np.median(L0[m])), 2.2); s = s+slope(nd.gaussian_filter(L0, .7)-L1, 7.); col = np.clip(col, 0, 1); ro[:] = .52; shade = .55+.45*np.clip(ao*1.15, 0, 1)
        if name == "head":
            q = pos-J["head"]; hx, hy, hz = np.abs(q[..., 0]), q[..., 1], q[..., 2]; grain = noise(1.1, 8); st = nd.gaussian_filter(np.random.default_rng(9).random((N, N)), (2.6, .55)); st = np.clip(.5+(st-st.mean())/st.std()*.28, 0, 1)
            edge = (noise(5, 11)-.5)*.012; back = sm(.022, .036, hy+edge)*sm(-.074, -.056, hz+edge+.10*np.clip(.06-hy, 0, .06)); burn = sm(.050, .058, hx)*sm(-.040, -.034, hy+edge)*sm(.006, -.002, hy)*sm(-.014, -.002, hz+edge); temple = sm(-.034, -.026, hy+edge)*sm(.026, .036, hz+edge)*sm(.045, .055, hx); ear = np.exp(-(np.maximum(hx-.074, 0)/.0035)**2); hair = np.clip(np.maximum.reduce([back, burn, temple])*np.where(hx > .0745, ear, 1), 0, 1)*(.72+.45*(st-.3)); hair = np.clip(hair, 0, .95); col = col*(1-hair[..., None])+hexc(0x2c1c12)*(.55+.9*st)[..., None]*hair[..., None]; ro = ro+.25*hair; s = s+slope(st*hair, .22)
            jaw = sm(-.030, -.052, hz)*sm(.012, -.014, hy)*sm(-.125, -.10, hz); lip = np.maximum(sm(-.040, -.034, hy+.0)*0, np.exp(-((hz+.0600)/.0125)**4)*sm(.030, .022, hx)*(hy < -.05)); must = np.exp(-((hz+.0425)/.0075)**2)*sm(.034, .024, hx)*(hy < -.06); beard = np.clip(jaw*(1-lip)+must, 0, 1)*(.45+.55*grain); col *= (1-.34*beard)[..., None]*np.array([.94, 1., 1.05])**beard[..., None]
            br = get("brows", "high"); tb = br["tri"]; f = [n for n in os.listdir(DATA+"/eyebrows/eyebrow001") if n.endswith(".png")][0]; bim = np.asarray(Image.open(DATA+"/eyebrows/eyebrow001/"+f).convert("RGBA"), np.float32)/255; bim = np.dstack([lin(bim[..., :3]), bim[..., 3]])
            # the brows are cards in front of the face: from every point of the skin look straight ahead (-y) onto them
            Pb = br["co"][tb]; near = np.argwhere(m & (hz > .012) & (hz < .062) & (hy < -.02)); X0 = pos[near[:, 0], near[:, 1]]; al = np.zeros(len(near)); bc = np.zeros((len(near), 3))
            for k in range(len(Pb)):
                a, b_, c_ = Pb[k][:, [0, 2]]; det = (b_[0]-a[0])*(c_[1]-a[1])-(c_[0]-a[0])*(b_[1]-a[1])
                if abs(det) < 1e-10: continue
                dx, dz = X0[:, 0]-a[0], X0[:, 2]-a[1]; uu = (dx*(c_[1]-a[1])-(c_[0]-a[0])*dz)/det; vv = ((b_[0]-a[0])*dz-dx*(b_[1]-a[1]))/det; i = np.nonzero((uu >= 0) & (vv >= 0) & (uu+vv <= 1))[0]
                if len(i): w = np.stack([1-uu[i]-vv[i], uu[i], vv[i]], -1)@br["M"][k]; g = sample(bim, w); al[i] = np.maximum(al[i], g[:, 3])
            a = np.zeros((N, N)); a[near[:, 0], near[:, 1]] = al; print("brow points", (al > .3).sum()); a = np.clip(a*1.1, 0, 1)[..., None]*.92; col = col*(1-a)+hexc(0x2a1a11)*a
    elif name == "eyes":
        f = pic(DATA+"/eyes/materials/brown_eye.png"); col = np.clip(sample(f, uvm)*1.25, 0, .85); ro[:] = .08; shade[:] = .82; s[:] = 0
    elif name == "beanie":
        a = uvm[..., 0]*2*np.pi*66; row = uvm[..., 1]*.245/.0046; w = np.abs(np.sin(a/2))**.6; st = .5+.5*np.cos(2*np.pi*(row+.5*np.abs(((a/np.pi) % 2)-1))); H_ = w*(.72+.28*st); fz = noise(1.2, 12); col = hexc(0xb02a1c)*(.42+.62*H_+.16*(fz-.5))[..., None]; s = s+slope(H_, .42); ro[:] = .95
    else:
        n1, n2 = noise(1.3, 13), noise(10, 14); ax = -(y-J["an_l"][1]); az = z-J["an_l"][2]; ro[:] = .85
        if name[:-1] == "upper":
            col = hexc(0x2c2c32)*(.75+.5*n1)[..., None]; toe = sm(.128, .131, ax); heel = sm(-.030, -.033, ax); q = ax-az*.9; strip = (q > .046) & (q < .100) & (az < -.004) & (ax < .125); col = np.where(strip[..., None], hexc(0x56565e)*(.8+.4*n1)[..., None], col); col = col*(1-.25*heel)[..., None]
            stv = lambda v: np.maximum(lines(v, .0022, .0008), lines(v, .0048, .0008)); th = np.maximum(np.maximum(stv(np.abs(ax-.129)), stv(np.abs(ax+.031))), np.maximum(stv(np.abs(q-.046)), stv(np.abs(q-.100)))*(az < -.004)*(ax < .125))*(np.sin((x+az)*2*np.pi/.0035) > -.3); col = col*(1-th[..., None]*.8)+hexc(0x9a968c)*th[..., None]*.8; s = s+slope(n1, .10)-slope(lines(np.abs(ax-.129), 0, .001), .3); scuff = sm(.60, .8, n2)*sm(.10, .16, ax)*n1; col = col*(1-scuff[..., None])+hexc(0x6a665e)*scuff[..., None]
        elif name[:-1] == "sole":
            col = hexc(0xcfcabd)*(.86+.14*n1)[..., None]; band = lines(az, -.0605, .0022); col = col*(1-band[..., None])+hexc(0x26262b)*band[..., None]; bot = sm(-.0785, -.081, az); col = col*(1-bot[..., None])+hexc(0x7d6242)*bot[..., None]; dirt = np.clip(sm(-.055, -.080, az)*.55+n2*.45-.15, 0, 1); col *= (1-.45*dirt)[..., None]*np.array([1, .95, .84])**dirt[..., None]; ro[:] = .7
        elif name[:-1] == "tongue": col = hexc(0x3a3a40)*(.8+.4*n1)[..., None]
        elif name[:-1] == "collar": col = hexc(0x1e1e22)*(.8+.4*n1)[..., None]
        else: col = hexc(0xc9c4b6)*(.80+.25*(np.sin((uvm[..., 0]*14+uvm[..., 1])*2*np.pi) > 0))[..., None]
    col = col*np.repeat(shade[..., None], 3, -1)**np.array([.92, 1., 1.05]) if name in ("head", "hands") else col*shade[..., None]
    g = nd.binary_dilation(m, iterations=8) & ~M[L]; C[L][g] = spread(col.astype(np.float32), m)[g]; S[L][g] = spread(s.astype(np.float32), m)[g]; RO[L][g] = spread(ro.astype(np.float32), m)[g]; M[L] |= g; print(name, "%.0f%% of the picture" % (100*m.mean()), "mean colour", (srgb(col[m].mean(0))*255).astype(int))
for L in range(4):
    c = C[L].copy(); c[~M[L]] = c[M[L]].mean(0); Image.fromarray((srgb(np.clip(c*.4, 0, 1))*255+.5).astype(np.uint8)).save("%s/assets/surfaces/%02d_hero_%s_c.jpg" % (ROOT, 17+L, NAMES[L]), quality=90, subsampling=0, optimize=True)
    s = np.clip(S[L], -1, 1)*.5+.5; Image.fromarray((np.dstack([s, np.clip(RO[L], 0, 1)])*255+.5).astype(np.uint8)).save("%s/assets/surfaces/%02d_hero_%s_n.jpg" % (ROOT, 17+L, NAMES[L]), quality=88, subsampling=0, optimize=True)

# ---- the model
def turn(v): return np.stack([-v[..., 1], v[..., 2], -v[..., 0]], -1)      # Blender's directions to the game's: x ahead, y up, z to his right
def level(i):
    V, T = [], []; base = 0
    for n in names:
        if layer[n] < 0: continue
        try: a = get(n, str(i))
        except KeyError: continue
        if "tri" not in a: continue
        if n == "jeans":                                       # what the tee hides lies closer to the body, the top is left out
            z = a["co"][:, 2]; a["co"] = a["co"]-a["no"]*(.016*sm(HEM-.005, HEM+.05, z))[:, None]; k = ~(z[a["tri"]] > .93).all(1); a["tri"], a["UV"] = a["tri"][k], a["UV"][k]
        if n == "head":                                        # what lies under the tee goes in, the shoulders go away: they came through when he raised an arm
            c = a["co"]; far = np.hypot(c[:, 0]/.080, (c[:, 1]+.018)/.076)*(c[:, 2] < 1.52); k = ~(far[a["tri"]] > 1.30).all(1)
            a["co"] = c-a["no"]*(.014*np.maximum(sm(-.004, -.030, c[:, 2]-1.458-.27*(c[:, 1]+.092)), sm(1.02, 1.2, far)))[:, None]; a["tri"], a["UV"] = a["tri"][k], a["UV"][k]
        if n == "sleeves":                                     # thinner where the wide sleeve of the tee covers them
            c = a["co"]; q = np.where(c[:, :1] > 0, J["sh_l"], J["sh_r"]); e = np.where(c[:, :1] > 0, J["el_l"], J["el_r"]); u = ((c-q)*(e-q)).sum(1)/((e-q)**2).sum(1); a["co"] = c-a["no"]*(.011*sm(.90, .76, u))[:, None]
        if n == "tee": a["co"] = a["co"]+a["no"]*(.008*sm(HEM+.12, HEM+.05, a["co"][:, 2]))[:, None]
        t = a["tri"]; co = a["co"]+a.get("relax", 0); fist = a["co"]+a.get("curl", 0); W = a["W"]
        def normals(c):
            f = np.cross(c[t[:, 1]]-c[t[:, 0]], c[t[:, 2]]-c[t[:, 0]]); o = np.zeros_like(c); [np.add.at(o, t[:, k], f) for k in range(3)]; return unit(o)
        no = a["no"] if n != "hands" else normals(co); fn = no if n != "hands" else normals(fist); shade = np.full(len(co), 255.)
        c = t.reshape(-1); uv = a["UV"].reshape(-1, 2); key = np.concatenate([c[:, None], np.round(uv*4096)], 1); _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); ix = c[first]; uv = uv[first]; tr = inv.reshape(-1, 3)
        P, Q, F, G, W, D = co[ix], no[ix], fist[ix], fn[ix], W[ix], shade[ix]
        if n in ("jeans", "tee", "sleeves"):                   # open ends are folded in, so that the cloth has a thickness and an inside
            e = {}; 
            for k, q in enumerate(t):
                for j in range(3): e.setdefault(tuple(sorted((q[j], q[(j+1) % 3]))), []).append((k, j))
            add = [[], [], [], [], []]; at = len(P); nt = []
            for v in e.values():
                if len(v) != 1: continue
                k, j = v[0]; A, B = tr[k][j], tr[k][(j+1) % 3]; inn = P[tr[k][(j+2) % 3]]-(P[A]+P[B])/2; inn -= (P[B]-P[A])*(inn@(P[B]-P[A]))/max((P[B]-P[A])@(P[B]-P[A]), 1e-9); inn /= max(np.linalg.norm(inn), 1e-9); m = at+len(add[0])
                for w, dep, up, sh in ((A, 0, 0, 215), (B, 0, 0, 215), (A, .0025, .002, 150), (B, .0025, .002, 150), (A, .005, .014, 90), (B, .005, .014, 90)): add[0].append(P[w]-Q[w]*dep+inn*up); add[1].append(-Q[w] if dep else -inn); add[2].append(uv[w]); add[3].append(W[w]); add[4].append(sh)
                nt += [(m+1, m, m+2), (m+1, m+2, m+3), (m+3, m+2, m+4), (m+3, m+4, m+5)]
            if nt: P = np.concatenate([P, add[0]]); Q = np.concatenate([Q, add[1]]); F = P; G = Q; uv = np.concatenate([uv, add[2]]); W = np.concatenate([W, add[3]]); D = np.concatenate([D, add[4]]); tr = np.concatenate([tr, nt])
        order = np.argsort(-W, 1)[:, :4]; w4 = np.take_along_axis(W, order, 1); w4 = w4/w4.sum(1, keepdims=True); q8 = np.floor(w4*255); q8[:, 0] += 255-q8.sum(1); rec = np.zeros(len(P), np.dtype([("p", "<i2", 3), ("n", "i1", 3), ("layer", "u1"), ("uv", "<u2", 2), ("b", "u1", 4), ("w", "u1", 4), ("cp", "<i2", 3), ("cn", "i1", 3), ("shade", "u1")]))
        rec["p"] = np.round(turn(P)*1e4); rec["n"] = np.round(turn(Q)*127); rec["layer"] = layer[n]+(128 if n in ("head", "hands") else 0); rec["uv"] = np.round(np.clip(uv, 0, 1)*65535); rec["b"] = order; rec["w"] = q8; rec["cp"] = np.round(turn(F)*1e4); rec["cn"] = np.round(turn(G)*127); rec["shade"] = D
        V.append(rec); T.append(tr+base); base += len(P)
    return np.concatenate(V), np.concatenate(T).astype("<u2")
joints = turn(Z["joints"]).astype("<f4"); out = b"MAN1"+struct.pack("<I", len(joints))+joints.tobytes()
for i in (0, 1):
    v, t = level(i); assert v.dtype.itemsize == 32 and len(v) < 65536; out += struct.pack("<II", len(v), len(t))+v.tobytes()+t.tobytes(); print("level", i, len(v), "corners", len(t), "triangles")
open(ROOT+"/assets/models/hero.man", "wb").write(out); print(len(out), "bytes")
