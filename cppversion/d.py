import matplotlib.pyplot as plt 
import matplotlib.animation as animation
from matplotlib.collections import LineCollection
import numpy as np
points = [(-5, 3), (2, 2) , (0, 8), (-2, 5)]
def readfile(filename):
    points = []
    segs = []
    with open(filename) as f:
        line = f.readline()
        n = int(line) 
        for i in range(n):
            line = f.readline()
            points.append(tuple([float(e) for e in line.split()]))
        while True:
            line = f.readline()
            # end of the File 
            if not line: break
            lst = line.split()
            lst = [float(e) for e in lst]
            x1, y1, x2, y2 = tuple(lst)
            segs.append(((x1,y1), (x2, y2)))
        return points, segs 
readfile("v.txt")
def draw():
    #segments = [
        #[(-3.75, -1.5),(-4, 1.5)],
        #[(-3.75, -1.5),(2, 6.1667)],
        #[(-3.75, -1.5),(-10, 11)],
    #]
    vfile = "v.txt"
    points, segments = readfile(vfile)
    lc = LineCollection(segments)
    x, y = zip(*points)
    fig, ax = plt.subplots()
    ax.scatter(x, y)
    ax.add_collection(lc)
    lb = (-20, -20)
    rt = (20, 20)

    ax.set_xlim(-20, 20)
    ax.set_ylim(-20, 20)
    ax.set_aspect('equal')
    plt.show()
def parabolas(yl):
    fig, ax = plt.subplots()
    x, y = zip(*points)
    ax.scatter(x, y)
    paralist = []
    x = np.arange(-10,20,0.1)
    for site in points:
        px, py = site
        if py <= yl: continue
        y = x**2 - 2 * px * x + px**2 + py**2 - yl**2
        y = y/2/(py - yl)
        paralist.append(y) 
    for pa in paralist:
        ax.plot(x,pa)
    ax.set_ylim(-5, 15)
    im = plt.plot()

n_steps = 200 
xmin = -20
xmax = 20
ymin = -8 
ymax = 10
def updateLines(frame):
    print(frame)
    yl = ymax +(ymin - ymax) / n_steps * frame 
    x = np.arange(xmin,xmax,0.2)
    for i, site in enumerate(points):
        print(i, site, yl)
        px, py = site
        if py <= yl:
            lines[i].set_data([],[])
            continue
        else:
            y = x**2 - 2 * px * x + px**2 + py**2 - yl**2
            y = y/2/(py - yl)
            lines[i].set_data(x,y)
    lines[-1].set_data(x, yl * np.ones(len(x)))
    return lines

fig, ax = plt.subplots()
ax.set_ylim(-20, 20)
ax.set_xlim(-20, 20)
x, y = zip(*points)
ax.scatter(x, y)
lines = [ax.plot([], [])[0] for _ in points]
lines.append(ax.plot([],[])[0])
ani = animation.FuncAnimation(fig, updateLines, n_steps, interval = 200)
plt.show()