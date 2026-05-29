import heapq
import math
import random
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation, PillowWriter
from matplotlib.collections import LineCollection
import numpy as np


EPS = 1e-9

# ----------------------------
# Data structures
# ----------------------------

class Point:
    def __init__(self, x, y):
        self.x = x
        self.y = y
    def __str__(self):
        return "({:.2f},{:.2f})".format(self.x, self.y)
    def __repr__(self):
        return self.__str__()
    def toTuple(self):
        return (self.x, self.y)
    def __iter__(self):
        li = [self.x, self.y]
        for i in range(2):
            yield li[i]
    def __eq__(self, other):
        return self.x == other.x and self.y == other.y 
    def __lt__(self, other):
        return self.y > other.y or self.y == other.y and self.x < other.x

class Event:
    def __init__(self, y, x, e_type, point=None, arc=None, center=None, radius=None):
        self.y = y
        self.x = x
        self.type = e_type
        self.point = point
        self.arc = arc
        self.valid = True


        # circle events:
        self.pqr = None 
        # for circle events, extra information is needed: the center and radius of the circle, and the three points that define it
        if e_type == 'circle':
            p = arc.prev.p 
            q = arc.p 
            r = arc.next.p 
            self.pqr = (p, q, r)
            self.center = center
            self.radius = radius
    def __lt__(self, other):
        return self.y > other.y or  self.y == other.y and self.x < other.x
    def __str__(self):
        if self.type == "site":
            return f"Event(y={self.y}, x={self.x}, type={self.type})"
        else:
            return f"Event(y={self.y}, x={self.x}, type={self.type}, arc={self.arc.p})"
    def __repr__(self):
        return self.__str__()
    def circle_event_eq(self, pqr):
        l2 = list(pqr)
        l1 = list(self.pqr)
        l1.sort()
        l2.sort()
        if l1[0] == l2[0] and l1[1] == l2[1] and l1[2] == l2[2]:
            return True 
        else:
            return False  


class HalfEdge:
    def __init__(self, p, q, start=None):
        self.p = p              # site 1
        self.q = q              # site 2
        self.start = start      # (x, y)
        self.end = None
        self.twin = None        # the other half of the same edge
        self.pendp = None 
    def direction(self):
        dx = self.q.y - self.p.y
        dy = -(self.q.x - self.p.x)
        return dx, dy
    def update_pend(self, np):
        self.pendp = np 
        return 
    def to_segment(self):
        if self.end is None and self.pendp is None :
            return None 
        elif self.end is not None:
            return ((self.start.x, self.start.y), (self.end.x, self.end.y))
        else:
            return ((self.start.x, self.start.y), (self.pendp.x, self.pendp.y))
    def uncompleted_to_seg(self):
        assert self.end is None
        dx = self.p.x - self.q.x 
        dy = self.p.y - self.q.y 
        return ((self.start.x, self.start.y), (self.start.x + dy, self.start.y - dx))
    def given_end_to_seg(self, ep):
        return ((self.start.x, self.start.y), (ep.x , ep.y))

class Arc:
    def __init__(self, p):
        self.p = p
        self.prev = None
        self.next = None
        self.event = None
        self.left_edge = None 
        self.right_edge = None 

    def __str__(self):
        return f"Arc({self.p.x}, {self.p.y})"
    def __repr__(self):
        return self.__str__()
    
# ----------------------------
# Fortune algorithm
# ----------------------------

class Fortune:
    def __init__(self, points):
        self.points = points
        self.events = []
        self.arcs = None
        self.vertices = []
        self.sweepline = 10
        self.edges = []
        for p in points:
            heapq.heappush(self.events, Event(p.y, p.x,"site", point=p))
    def next_event_y(self):
        # we need to care about valid or delete
        return self.events[0].y if self.events else None
    def step(self):
        if not self.events:
            return False

        event = heapq.heappop(self.events)
        self.sweepline = event.y
        #if event.valid == False:
        #    return True
        print(f"Processing event: {str(event)}")
        print("Befor: Current beachline:")
        self._arcs_print()
        if event.type == 'site':
            self.handle_site(event.point)
        elif event.type == 'circle':
            self.handle_circle(event)
        print("After: Current beachline:")
        self._arcs_print()
        print("event queue")
        print(self.events)
        return True



    def delete_associated_event(self, arc, pqr=None):
        newq = []
        # delete from the event queue, may be deleted later 
        
        for i , e in enumerate(self.events): 
            if e.type == 'circle':
                if e.arc == arc:# or e.arc.prev == arc or e.arc.next == arc:
                    print("del",e)
                    continue
                elif pqr != None and e.circle_event_eq(pqr) == True:
                    print("?", e)
                    continue 
            newq.append(e)
        
        self.events.clear()
        for e in newq:
            self.events.append(e)
        heapq.heapify(self.events)
    def change_associated_event(self, above_arc, left, right):
        # pass 
        pass 
    def handle_site(self, p):
        if self.arcs is None:
            self.arcs = Arc(p)
            return

        above_arc = self.find_above_arc(p.x)
        print("above arc: {}".format(above_arc))
        # If the new point is directly below an existing arc, we need to split that arc
        self.delete_associated_event(above_arc)

        # add_edge info
        yinter = parabola_y(p.x, above_arc.p.x, above_arc.p.y, self.sweepline)   
        interp = Point(p.x, yinter)
        new_arc = Arc(p)
        left = Arc(above_arc.p)
        right = Arc(above_arc.p)
        #self.change_associated_event(above_arc, left, right)

        left.prev = above_arc.prev
        left.next = new_arc
        new_arc.prev = left
        new_arc.next = right
        right.prev = new_arc
        right.next = above_arc.next


        if left.prev:
            left.prev.next = left
        if right.next:
            right.next.prev = right
        if above_arc == self.arcs:
            self.arcs = left
        
        # half edge part
        # e2 is the left edge 
        e1 = HalfEdge(above_arc.p, p, start=interp)
        e2 = HalfEdge(p, above_arc.p, start=interp)

        e1.twin = e2
        e2.twin = e1

        self.edges.append(e1)
        self.edges.append(e2)

        # keep the former edge information
        left.left_edge = above_arc.left_edge
        right.right_edge = above_arc.right_edge
        
        # l, r edge update 
        new_arc.left_edge = e2 
        new_arc.right_edge = e1 
        left.right_edge = e2 
        right.left_edge = e1 

        assert left.right_edge == new_arc.left_edge
        assert new_arc.right_edge == right.left_edge


        self.check_circle(left)
        self.check_circle(right)

    def handle_circle(self, event):
        # start 
        arc = event.arc # arc to be removed
        # valid check
        p, q, r = event.pqr
        if p == arc.prev.p and q == arc.p and r == arc.next.p:
            pass 
        else:
            print("Invalid circle Event")
            return 
        
        # valid 
        self.delete_associated_event(arc, event.pqr)
        # add_edge info
        circle_center = event.center
        self.vertices.append((circle_center.x, circle_center.y))

        # left, mid, right point is p , q , r 
        p = arc.prev.p 
        q = arc.p 
        r = arc.next.p 

        # Half Edge part 
        left_e = arc.left_edge 
        right_e = arc.right_edge 
        
        # complete these edges
        left_e.end = circle_center
        right_e.end = circle_center

        # new edge  e2 is not necessary 
        # how to decide the half edge belongs to who ?
        e1 = HalfEdge(p, r, start=circle_center)
        # e2 = HalfEdge(p, r, start= None)
        # e2.end = circle_center

        # e1.twin = e2 
        # e2.twin = e1 

        self.edges.append(e1)
        # self.edges.append(e2) 

        if arc.prev:
            arc.prev.next = arc.next
        if arc.next:
            arc.next.prev = arc.prev


        # link the new edge e1 
        arc.prev.right_edge = e1 
        arc.next.left_edge = e1 

        if arc.prev:
            self.check_circle(arc.prev)
        if arc.next:
            self.check_circle(arc.next)
        arc.prev = None 
        arc.next = None 
    # linked list can not use binary search, we need to iterate through the arcs to find the one above the new point
    def find_above_arc(self, x):
        arc = self.arcs
        while arc:
            if arc.next is None:
                print("the last arc, return it")
                return arc
            print("print arc.next")
            print(arc.next)
            point = self._right_arc_intersection(arc, self.sweepline)
            if point.x > x:
                return arc
            elif point.x == x:
                print("degenerate case: point is directly below the breakpoint, we will choose the left arc")
                return arc 
            arc = arc.next
        return None

    # we don't check arc.next, the caller should check it.
    def _right_arc_intersection(self, arc, sweep_y):
        if(abs(arc.p.y - sweep_y) < EPS):
            return Point(arc.p.x, parabola_y(arc.p.x, arc.next.p.x, arc.next.p.y, sweep_y))
        return parabola_intersection(arc.p.x, arc.p.y, arc.next.p.x, arc.next.p.y, sweep_y)
    def _arcs_print(self):
        print("sweep_y: ",self.sweepline)
        arc = self.arcs
        res = []
        while arc:
            res.append(str(arc))
            if(arc.next):
                p = self._right_arc_intersection(arc, self.sweepline)
                res.append(str(p))
            
            arc = arc.next
        print(" -> ".join(res))

    def check_circle(self, arc):
        if arc.prev is None or arc.next is None:
            return None 

        print("Checking circle event for arc:BEGIN", arc)
        a, b, c = arc.prev.p, arc.p, arc.next.p
        print(a, b, c)
        res = circumcenter(a, b, c)
        print("circumcenter result: ", res)
        if res is None:
            return None
        center, radius = res
        event_y = center.y - radius
        print(event_y, self.sweepline)
        # we have need to check if the arc is really converging
        
        def check_convergence(l, mid, r, sweep_y, center, radius):
            dy = 0
            pp1 = parabola_intersection(l.x, l.y, mid.x, mid.y, sweep_y - dy)
            pp2 = parabola_intersection(mid.x, mid.y, r.x, r.y, sweep_y - dy)
            d1 = (pp2.x - pp1.x) **2 + (pp2.y - pp1.y) **2
            dx = pp2.x - pp1.x 
            
            ddy = (sweep_y - (center.y - radius)) / 2
            print(ddy)
            pp1_2 = parabola_intersection(l.x, l.y, mid.x, mid.y, sweep_y - dy - ddy)
            pp2_2 = parabola_intersection(mid.x, mid.y, r.x, r.y, sweep_y - dy - ddy)

            # judge the direction
            dir1x , dir1y = pp1_2.x - pp1.x, pp1_2.y - pp1.y 
            dir2x , dir2y = pp2_2.x - pp2.x, pp2_2.y - pp2.y
            dir1centerx, dir1centery = center.x - pp1.x, center.y - pp1.y 
            dir2centerx, dir2centery = center.x - pp2.x, center.y - pp2.y 
            dot1 = dir1centerx * dir1x + dir1centery * dir1y 
            dot2 = dir2centerx * dir2x + dir2centery * dir2y 
            if dot1 > 0 and dot2 > 0:
                return True
            if dot1 < 0 or dot2 < 0:
                return False 
            if dot1 == 0 or dot2 == 0:
                print("what case?")
                return True 
            """
            print(pp1.x, pp2.x)
            if d1 <= 0.0:
                return False
            print(pp1,pp2)
            ddy = (sweep_y - (center.y - radius)) / 2
            print(ddy)
            pp1_2 = parabola_intersection(l.x, l.y, mid.x, mid.y, sweep_y - dy - ddy)
            pp2_2 = parabola_intersection(mid.x, mid.y, r.x, r.y, sweep_y - dy - ddy)

            # check swap 
            print("check swap ")
            pp3 = parabola_intersection( mid.x, mid.y,l.x, l.y, sweep_y - dy - ddy)
            #print(pp1, pp3)
            print(pp1, pp2)
            print("end c s ")
            #
            d2 = (pp2.x - pp1.x) ** 2 + (pp2.y - pp1.y)**2

            print(pp1.x, pp2.x)
            if d2 < d1:
                return True 
            return False
            """
        # very good way to check the convergence
        if check_convergence(a,b,c,self.sweepline, center, radius) \
        and event_y < self.sweepline:
            print("Good:")
            event = Event(event_y, center.x, "circle", arc=arc, center=center, radius=radius)
            arc.event = event
            heapq.heappush(self.events, event)
            print("Circle event added:", res)
            return res
        return None

# ----------------------------
#    math utilities
# ----------------------------
def IsRightOfLine(start, end, point):
    return ((end.x - start.x) * (point.y - start.y) - (end.y - start.y) * (point.x - start.x)) <= 0
def compute_right_bisector(p1, p2):
    cx = (p1.x + p2.x) / 2
    cy = (p1.y + p2. y) / 2
    dx = p2.x - p1.x
    dy = p2.y - p1.y
    return Point(cx, cy), Point(dy, -dx)
def compute_down_bisector(p1, p2, sweep_y):
    cx = (p1.x + p2.x) / 2
    cy = (p1.y + p2. y) / 2
    dy = 0.001
    pp1 = parabola_intersection(p1.x, p1.y, p2.x, p2.y, sweep_y)
    pp2 = parabola_intersection(p1.x, p1.y, p2.x, p2.y, sweep_y - dy)
    dx = pp2.x - pp1.x
    dy = pp2.y - pp1.y
    return Point(cx, cy) ,  Point(dx, dy)
    # possible sol is -dy, dx
def compute_intersection(c1, d1, c2, d2):
    bx = c1.x - c2.x
    by = c1.y - c2.y
    det = d1.x * d2.y - d1.y * d2.x 
    if det == 0:
        return None 
    else:
        # solution is 
        t2 = (d2.y *bx - d2.x * by) / det 
        t1 = - (-d1.y * bx + d1.x * by) / det
        return (t1, t2) 
        
def circumcenter(a, b, c):
    bx = b.x - a.x
    by = b.y - a.y
    cx = c.x - a.x
    cy = c.y - a.y
    D = 2 * (bx * cy - by * cx)
    bs = bx * bx + by * by
    cs = cx * cx + cy * cy

    if abs(D) < EPS:
        return None

    ux = (cy * bs - by * cs) / D
    uy = (bx * cs - cx * bs) / D
    center = Point(ux+a.x, uy+a.y)
    radius = math.sqrt((ux)**2 + (uy)**2)
    return center, radius

def parabola_y(x, fx, fy, sweep_y):
    if abs(fy - sweep_y) < EPS:
        return float('inf')
    return ((x - fx)**2) / (2*(fy - sweep_y)) + (fy + sweep_y)/2
# f1 is the left one and f2 is the right one

def parabola_intersection(fx1, fy1, fx2, fy2, sweep_y):
    if abs(fy1 - fy2) < EPS:
        return Point((fx1 + fx2) / 2, (fy1 + fy2) / 2)
    elif abs(fy2 - sweep_y) < EPS:
        return Point(fx2, parabola_y(fx2, fx1, fy1, sweep_y))
    elif abs(fy1 - sweep_y) < EPS:
        return Point(fx1, parabola_y(fx1, fx2, fy2, sweep_y))
    h1 = fy1 - sweep_y  
    h2 = fy2 - sweep_y

    a = 0.5 * (1/h1 - 1/h2)
    b = fx2/ h2 - fx1/h1
    s1 = fx1*fx1 + fy1*fy1
    s2 = fx2*fx2 + fy2*fy2
    #c = (fy2 * s1 - fy1 * s2 + sweep_y * (s2 - s1) + sweep_y**2 * (fy1 - fy2)) / (2 * h1 * h2)

    disc = ((fx2 - fx1)**2 + (fy2 - fy1)**2) / (h1 * h2)
    if disc < 0:
        return None
    sqrt_d = math.sqrt(disc)
    x1 = (-b + sqrt_d) / (2*a)
    x2 = (-b - sqrt_d) / (2*a)

    # we need to determine which one is the correct intersection point
    y1 = parabola_y(x1, fx1, fy1, sweep_y)
    y2 = parabola_y(x2, fx1, fy1, sweep_y)

    # very important determinant 

    detr = (x1  - fx1) *  (fy2 - sweep_y) - (x1 - fx2) * (fy1 - sweep_y)
    if detr > 0:
        return Point(x1, y1)
    else:
        return Point(x2, y2)
    

def draw_beachline(fortune, ax):
    arc = fortune.arcs
    xs = [i * 0.1 for i in range(0, 100)]
    while arc:
        ys = [parabola_y(x, arc.p.x, arc.p.y, fortune.sweepline) for x in xs]
        ax.plot(xs, ys, color='green', linewidth=1)
        arc = arc.next

def draw_beachline_front(fortune, ax):
    arc = fortune.arcs
    x_begin = 0
    nax_x_end = 10
    step = 0.02

    while arc:
        if arc.next is None:
            x_end = 10

        elif abs(arc.p.y - fortune.sweepline) < EPS:
            arc = arc.next
            continue
        else :
            p = parabola_intersection(arc.p.x, arc.p.y, arc.next.p.x, arc.next.p.y, fortune.sweepline)
            x_end = p.x
        
        n = int((x_end - x_begin) / step)
        xs = [x_begin + i * step for i in range(n)]
        ys = [parabola_y(x, arc.p.x, arc.p.y, fortune.sweepline) for x in xs]
        
        ax.plot(xs, ys, color='green', linewidth=1)
        arc = arc.next
        x_begin = x_end

def draw_edges(fortune, ax):
    arc = fortune.arcs
    segs = []
    for e in fortune.edges:
        seg = e.to_segment()
        if seg:
            segs.append(seg)
    
    while arc:
        if arc.next is None:
            break 
        else:
            assert arc.right_edge != None 
            edge = arc.right_edge
            p = parabola_intersection(arc.p.x, arc.p.y, arc.next.p.x, arc.next.p.y, fortune.sweepline)
            edge.update_pend(p) 
            segs.append(edge.to_segment())
            segments = LineCollection(segs, colors='orange', linewidths=2)
            ax.add_collection(segments)
        arc = arc.next
def draw_final_edges(fortune, ax):
    segs = []
    for e in fortune.edges:
        seg = e.to_segment()
        if seg:
            segs.append(seg)
        else:
            pass # segs.append(e.uncompleted_to_seg())
    print(segs)
    segments = LineCollection(segs, colors='orange', linewidths=2)
    ax.add_collection(segments)
# ----------------------------
# Demo animation
# ----------------------------

def main():
    random.seed(150) 
    pts = [Point(2, 8), Point(5, 5.6),
     Point(8, 7), Point(4, 3), 
     Point(4, 8.5), Point(7.8, 2)]

    pts = [Point(2, 8), Point(5, 5.6),
     Point(8, 7), Point(4, 3), 
     Point(4, 8.5), Point(7.8, 2),
     Point(1.5, 1.5)]
    pts = [Point(2, 8), Point(5, 5.6),
     Point(8, 7), Point(4, 3), 
     Point(4, 8.5), Point(7.8, 2),
     Point(1.5, 4.1)]
    
    pts = [Point(2, 8), Point(5, 5.6),
     Point(8, 7), Point(4, 3), 
     Point(4, 8.5), Point(7.8, 2),
     Point(1.5, 3.3)]
    pts = [Point(2, 8), Point(5, 5.6),
     Point(8, 7), Point(4, 3), 
     Point(4, 8.5), Point(7.8, 2)
     ,Point(7.01, 4.01),
     Point(0.5, 6),
     Point(1.5, 1.5)]
    pts = [Point(2, 8), Point(5, 5.6),
     Point(8, 7), Point(4, 3), 
     Point(4, 8.5), Point(7.8, 2)
     ,Point(7.01, 4.01),
     Point(0.5, 6),
     Point(1.5, 1.5), 
     Point(2.4, 4.1), Point(9.7,5), Point(6.2, 9), Point(8.4, 7.1), Point(5.5, 0.4)]
     
    
    N = 8
    
    # sloved by convergence check??
    #pts = [ Point(8, 7) , Point(4, 8.5), Point(7.8, 2)]
    fortune = Fortune(pts)

    fig, ax = plt.subplots(figsize=(6,6))
    VIS_SPEED = 0.2
    visual_sweep = 10.0  # start above all points
    target_sweep = None 
    final_sweep = -6.0
    after_last_event = False 
    def update(frame):
        ax.clear()
    #    global visual_sweep, target_sweep
        nonlocal visual_sweep, target_sweep, final_sweep, after_last_event

        # If no target, pull next event
        if target_sweep is None and fortune.events:
            target_sweep = fortune.next_event_y()

        # Smooth sweep movement toward next event
        if target_sweep is not None:
            if visual_sweep - VIS_SPEED > target_sweep:
                visual_sweep -= VIS_SPEED
                running = True
            else:
                # we reached event → commit step()
                visual_sweep = target_sweep
                fortune.sweepline = visual_sweep

                running = fortune.step()

                # reset target
                target_sweep = None

                if not running:
                    after_last_event = True
        else:
            after_last_event = True

        if after_last_event:
            if visual_sweep > final_sweep:
                visual_sweep -= VIS_SPEED
            else:
                visual_sweep = final_sweep

        fortune.sweepline = visual_sweep
       
        # draw sites
        xs = [p.x for p in pts]
        ys = [p.y for p in pts]
        ax.scatter(xs, ys, color='red')

        # draw vertices
        if fortune.vertices:
            vx, vy = zip(*fortune.vertices)
            ax.scatter(vx, vy, color='blue')

        # draw beachline and edges
        if fortune.arcs:
            draw_beachline_front(fortune, ax)
            fortune._arcs_print()
            draw_edges(fortune, ax)
        
        # draw sweepline
        ax.axhline(fortune.sweepline, color='purple', linestyle='--')
        
        ax.set_xlim(0, 10)
        ax.set_ylim(0, 10)
        #ax.invert_yaxis()
        ax.set_title("Fortune's Algorithm (Animated)")

        if after_last_event and visual_sweep <= final_sweep:
            ani.event_source.stop()
            print("already stop")
            #draw_final_edges(fortune, ax)
    MAX_FRAMES = 30 + int(12 / VIS_SPEED)
    ani = FuncAnimation(fig, update,frames = MAX_FRAMES, interval=800)
    writer = PillowWriter(fps=5)
    ani.save("fortune_algorithm.gif", writer=writer)
    plt.show()


if __name__ == "__main__":
    main()