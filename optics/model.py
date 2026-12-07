"""Optical feasibility, no fitted photometry. Run from any directory with Python 3 and NumPy."""
from pathlib import Path
import csv
import math
import numpy as np

HERE = Path(__file__).resolve().parent
F, BFL, R = 20.1, 12., 11.25  # optical and aperture dimensions, mm
FULL_BEACON = 375 * 303 / 1400 * .90   # lm, assumed hot derating
GAIN = np.array([587., 933.]) / 500    # lumens/mA at 85 C case
XY = np.array([[.5496, .4081], [.3818, .3797]])
FLOOR = 32
FULL = 4095

def csvout(name, header, rows):
    with (HERE / name).open("w", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(header)
        for row in rows:
            w.writerow([round(v, 5) if isinstance(v, (float, np.floating)) else v for v in row])

def ambient():
    """Continuous reference and a quantized floor sensitivity example."""
    rows = []
    for cct in [1800, 2000, 2100, 2700, 3200, 4000]:
        cool_share = (1/1800 - 1/cct) / (1/1800 - 1/4000)
        mix = np.array([1-cool_share, cool_share]) * GAIN[0] / GAIN
        for linear in [1., .1, .01, FLOOR/FULL]:
            code = np.rint(FULL * linear * mix)
            code[code < FLOOR] = 0  # sensitivity example; see firmware for actual mapping
            flux = code / FULL * 166 * 2 * GAIN
            xyz = np.array([XY[:,0]/XY[:,1], np.ones(2), (1-XY.sum(axis=1))/XY[:,1]]) @ flux
            xy = xyz[:2]/xyz.sum() if xyz.sum() else [None,None]
            rows.append([cct,linear,*code.astype(int),flux.sum()*.55,flux.sum()*.70,flux.sum()*.85,*xy])
    assert rows[0][2:4] == [FULL, 0]
    assert max(r[5] for r in rows) < 280
    return rows

def disk(count, radius):
    # Equal-area deterministic spiral; flux weighting happens below.
    i = np.arange(count)
    theta = i * np.pi * (3 - np.sqrt(5))
    r = radius * np.sqrt((i+.5)/count)
    return np.array([r*np.cos(theta),r*np.sin(theta)])

def beam(gap):
    # Source modeled as a uniform 2 mm Lambertian disk at the apparent emitting plane.
    sx,sy = disk(37,1)[:,:,None]
    px,py = disk(2201,R)[:,None,:]
    s = gap + F-BFL
    dx,dy = px-sx,py-sy
    weight = FULL_BEACON * .92 * .88 * (R**2/2201/37) * s**2/(s*s+dx**2+dy**2)**2
    ax,ay = dx/s-px/F,dy/s-py/F  # exiting ray slopes in air
    theta = np.arctan(np.hypot(ax,ay)).ravel()
    idx = np.argsort(theta)
    cumulative = np.cumsum(weight.ravel()[idx])
    q = np.interp([.5,.9], cumulative/cumulative[-1], theta[idx])
    return px,py,ax,ay,weight,np.degrees(q)*2

def readings(gap, distance, inclination):
    px,py,ax,ay,weight,angles = beam(gap)
    # Plane normal makes angle incidence with the chief ray. Distances referenced to exit pupil.
    alpha = math.radians(inclination)
    z = (1000*distance - px*math.tan(alpha))/(1+ax*math.tan(alpha))
    x = (px+z*ax)/math.cos(alpha)
    y = py+z*ay
    # 4 x 6 equal area cells across an A5 page, used for mean and coarse uniformity.
    h = np.histogram2d(x.ravel(),y.ravel(),bins=[4,6],range=[[-74,74],[-105,105]],
                       weights=weight.ravel())[0]
    lux = h/(.148*.210/24)
    assert h.sum() <= weight.sum()*(1+1e-9)
    return [gap,distance,inclination,weight.sum(),*angles,lux.mean(),lux.min(),
            lux.max(),lux.min()/lux.mean(),lux.mean()*.25]

def run():
    csvout("ambient.csv",["UI_nominal_K","linear_intensity","warm_code","cool_code","lm_eta55",
                            "lm_eta70","lm_eta85","CIE_x","CIE_y"],ambient())
    rows = [readings(g,d,a) for g in [2.,5.,8.,11.] for d in [.30,.50,.75,.90] for a in [0,30,45]]
    assert rows[0][3] > rows[-1][3]
    assert rows[0][5] > rows[-1][5]
    assert all(0 <= r[9] <= 1 and r[7]<=r[6]<=r[8] for r in rows)
    csvout("beacon.csv",["gap_mm","throw_m","incidence_deg","lm_after_optic","EE50_full_deg",
                         "EE90_full_deg","A5_mean_lux","A5_min_cell_lux","A5_max_cell_lux",
                         "uniformity_min_mean","A5_mean_lux_at_quarter_current"],rows)
    print("24 ambient and 48 finite-source beacon cases passed (model consistency only)")

if __name__ == "__main__":
    run()
