#include<iostream>
#include<sstream>
#include<fstream>
#include<cstring>
#include<cstdio>
#include<cassert>
#include<vector>
#include<map>
#include<algorithm>
#include<cmath>
#include<tuple>
using std::vector;
using std::string;

std::vector<std::string> split(const std::string &s, char delim) {
    std::vector<std::string> elems;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, delim)) {
        if (!item.empty()) { // Optional: handles consecutive delimiters
            elems.push_back(item);
        }
    }
    return elems;
}
struct Point2d{
    float x, y;
    friend std::ostream& operator<<(std::ostream& os, const Point2d& p) {
        os << "(" << p.x << ", " << p.y << ")";
        return os; // Return the stream
    }
    string tostr(){
        return "("+std::to_string(x) + "," + std::to_string(y) +")";
    }
};
typedef Point2d Point;
struct Vertex{
    string name;
    float x, y;
    static int vcount;
//    void* info;
    void* vertex_info;
    Vertex(const string& vname = "", float x = -1000.0, float y = -1000.0){
        if (vname.length() == 0){
            vcount++;
            name = "_v" + std::to_string(vcount) ;
        }
        else 
            name = vname;
        this->x = x;
        this->y = y;
    }
    void setCoordinate(float x, float y){
        this->x = x;
        this->y = y;
    }
};
int Vertex::vcount = 0;

struct Face;
struct HalfEdge{
    string name;
    Vertex* ori;
    HalfEdge* nxt;
    HalfEdge* prv;
    HalfEdge* twi;
    Face* incident_face; 
    //
    Point2d point;
    HalfEdge(const string& ename){
        name = ename; 
        ori = nullptr;
        nxt = prv = twi = nullptr;
        incident_face = nullptr;
    }
    friend std::ostream& operator<<(std::ostream& os, const HalfEdge& p) {
        os << p.name << ' ';
        if(p.ori == nullptr)
            os << "nil("<<p.point<<")->";
        else os << p.ori->name <<"->";
        if(p.twi->ori == nullptr)
            os <<"nil(" <<p.point;
        else os << p.twi->ori->name;
        return os; // Return the stream
    }
    
};
struct Face{
    string name;
    HalfEdge* outer_component;
    Face(const string& fname){this->name = fname; outer_component = nullptr;}
};
struct Mesh{
    vector<Face*> fs;
    vector<HalfEdge*> es;
    vector<Vertex*> vs;
    Vertex* findV(const string& vname){
        for (auto a:vs){
            if(a->name == vname)
                return a;
        }
        return nullptr;
    }
    // find or create
    HalfEdge* getE(const string& ename){
        for (auto a:es){
            if(a->name == ename)
                return a;
        }
        HalfEdge* ne = new HalfEdge(ename);
        this->es.push_back(ne);
        return ne;
    }
    void readfile(const string& filename){
        using std::cin; using std::endl;
        std::ifstream f(filename);
        string line, tstr, word, vname, ename;
        std::stringstream ss;
        vector<string> lst;
        Vertex* vp;
        HalfEdge * ep, *prev, *next, *twin;
        Face * facep;
        int num;
        float x, y;

        if(!f){
            std::cerr << "unable to open" <<std::endl;
        }
        while(std::getline(f, line)){
            lst = split(line, ' ');
            if(lst[0].at(0) == '#' && lst[0].at(1) == 'V'){
                num = std::stoi(lst[1]); 
                for (int i = 0; i < num; i++){
                    std::getline(f, line);
                    lst = split(line, ' ');
                    vp = new Vertex(lst[0], std::stof(lst[1]), std::stof(lst[2]));  
                    this->vs.push_back(vp);
                } 
            } else if(lst[0].at(0) == '#' && lst[0].at(1) == 'E'){
                num = std::stoi(lst[1]); 
                for (int i = 0; i < num; i++){
                    std::getline(f, line);
                    lst = split(line, ' ');
                    ep = this->getE(lst[0]);
                    vp = this->findV(lst[1]);  
                    twin = this->getE(lst[2]);
                    prev = this->getE(lst[3]);
                    next = this->getE(lst[4]);
                    ep->ori = vp;
                    ep->twi = twin; ep->prv = prev; ep->nxt = next;
                } 

            } else if(lst[0].at(0) == '#' && lst[0].at(1) == 'F'){
                num = std::stoi(lst[1]); 
                for (int i = 0; i < num; i++){
                    std::getline(f, line);
                    lst = split(line, ' ');
                    facep = new Face(lst[0]);
                    facep->outer_component = this->getE(lst[1]);
                    this->fs.push_back(facep);
                } 

            } else {
                continue;
            }
        }
    }
    void printdigram(){
        using std::cout; using std::endl;
        cout << "#V " << vs.size() <<endl;
        for(auto a: vs){
            cout << a->name << ' ' << a->x << ',' <<a->y<<endl;
        }
        cout << "#E " << es.size() <<endl;
        for(auto e: es){
            cout << e->name << ' ' << e->ori->name << ' ' 
                 << e->twi->name  << ' ' << e->prv->name 
                 <<' ' << e->nxt->name  << endl;   
        }
        cout << "#F " << fs.size() <<endl;
        for (auto f: fs){
            auto ep = f->outer_component;
            cout << f->name <<' ';
            while (ep->nxt != f->outer_component){
                cout << ep->name <<'-' << '>' ;
                ep = ep->nxt;
            }
            cout << ep->name <<endl;
        }
    }
};

void test(){
    Mesh* mesh = new Mesh(); mesh->readfile("d.txt");
    mesh->printdigram();
}

// Vorinoi Part
class VFace : public Face{
    public: 
        float sx, sy;
        vector<HalfEdge*> elst;
        using Face::Face;
        Point2d sitePoint(){
            Point2d res;
            res.x = sx;
            res.y = sy;
            return res;
        }
        void setPos(const Point2d& pos){
            sx = pos.x;
            sy = pos.y;
        }
    Point2d evalxy(double yl, double x0){
        // y = 1/(2(sy-yl))*(x-sx)^2 + (yl + sy)/2
        Point2d p;
        double cc, a;
        a =  2 * (sy - yl);
        p.x = x0;
        
        p.y = (x0*x0 - 2 * x0 * sx + sx* sx + sy*sy - yl*yl);
        p.y = p.y / a;
        return p;
    }
    Point2d intersectR(VFace* other, float yl, bool issmallroot){
        double a1, a2, b1, b2, c1, c2;
        double a, b, c, x1, x2;
        std::cout << this->sitePoint(); 
        double dnom = 2*(sy - yl); 
        double dnom2 = 2*(other->sy - yl);
        if(dnom == 0.0) return other->evalxy(yl, sx);
        if(dnom2 == 0.0) return evalxy(yl, other->sx );
        Point2d res;
        a1 = 1/dnom ;
        b1 = -2 * sx; 
        c1 = sx*sx + sy * sy - yl*yl;
        b1 /= dnom;
        c1 /=dnom;
        // other is the right 
        a2 = 1/ dnom2;
        b2 = -2* other->sx / dnom2;
        c2 = (other->sx*other->sx + other->sy*other->sy - yl*yl)/dnom2;
        if (a1 == a2) {
            std::cout<<'w';
            res.x = (c2 - c1) / (b2-b1);
            res.y = a1 * res.x * res.x + b1 * res.x + c1;
            return res;
        } else {
            a = a1 - a2, b = b1 - b2, c = c1 - c2;
            double delta = sqrt(b*b - 4*a*c);
            x1 = (-b + delta)/2/a;
            x2 = (-b - delta)/2/a;
            if(issmallroot){
                res.x =  std::min(x1,x2);
            }
            else {
                res.x =  std::max(x1,x2);
            }
            res.y = a1 * res.x * res.x + b1 * res.x + c1;
            return res;
        }
    }
};
std::tuple<Point2d,double> circumcircle(const Point2d& a,const Point2d& b,const Point2d & c){
    Point2d o = {-100, -100};
    double r, sb, sc, cx, cy, bx, by, ux, uy;
    double dnom;
    cx = c.x - a.x;
    cy = c.y - a.y;
    bx = b.x - a.x;
    by = b.y - a.y;
    dnom = 2 * (bx * cy - by * cx);
    if(dnom == 0.0){
        r = 0.0;
        return std::make_tuple(o, r);
    }
    sb = bx * bx + by * by;
    sc = cx * cx + cy * cy;
    ux = cy * sb - by * sc;
    uy = bx * sc - cx * sb;
    ux = ux/dnom;
    uy = uy/dnom;

    r = sqrt(ux * ux + uy * uy);
    o.x = ux + a.x; o.y = uy + a.y;
    return std::make_tuple(o, r);
}
struct Event;
struct State{
    enum {Inter, Parabola} type;
    VFace* p;
    VFace* pnxt;
    // linked List

    // only parabola type has event
    Event *event;
    // only inter type 
    int direction;
    
    HalfEdge* edge;
    bool smallroot;
    State(VFace* l, VFace* r = nullptr){
        if(r == nullptr) {
            type = Parabola;
            p = l; pnxt = r;
        } else {
            type = Inter;
            p = l; pnxt = r;
        }
        if(p == nullptr) std::cerr <<"state nullptr";
        event = nullptr;
    }
    bool operator == (const State& other){
        return p == other.p && pnxt == other.pnxt;
    }
    friend std::ostream& operator<<(std::ostream& os, const State& s) {
        if(s.type == State::Inter){
            os<<"Inter:" << '<'<< s.p->name << ','  << s.pnxt->name<<" dir:"<<s.direction<<'>';
        } else{
            os<<"Parabola:" << s.p->name; 
        }
        return os; // Return the stream
    }
};
int ComputeDirection(VFace* f1, VFace* f2){
    if(f1->sy == f2->sy){
        return 0;
    }
    double dx = f2->sx - f1->sx , dy = f2->sy - f1->sy;
    if(dx * dy > 0) return -1;
    else if(dx * dy < 0) return +1;
    std::cerr<< "should not occur\n";
    //
    return 1;
}

struct StateT{
    //State* head;
    vector<State*> list;

    vector<State*> freelist;
    State* findAboveArc(const Point2d& p){
        double yy = 10000.0;
        Point2d p1;
        State* res = nullptr;
        for(auto s: list){
            if(s->type == State::Inter){
                p1 =  s->p->intersectR(s->pnxt, p.y,s->smallroot);
                std::cout <<s->p->evalxy(p.y,p.x) <<s->pnxt->evalxy(p.y, p.x);
                std::cout << "interset point" << p1 << '\n';
                if(p1.x > p.x) break;
                else if (p1.x == p.x){
                    std::cout<<"degenerate"<<std::endl;
                }
                continue;
            } else {
                p1 = s->p->evalxy(p.y, p.x);            
                std::cout << s->p->name << p1 << '\n';
                if(p1.y <= yy){
                    res = s;
                    yy = p1.y;
                }
            }
        }
        return res;
    }

    State* InsertNewArc(VFace* f, State* above){
        if(f == nullptr) std::cerr << "face nullptr";
        if(above == nullptr){
            State *newArc = new State(f);
            list.push_back(newArc);
            std::cout << *newArc;
            return newArc;
        }
        auto it = std::find(list.begin(), list.end(), above);
        auto it1 = it;
        State *newArc = new State(f);
        State *newbreakArc = new State(above->p);
        State *newInter1 = new State(above->p, f);
        State *newInter2 = new State(f, above->p);
        newInter1->smallroot = true;
        newInter1->direction = -1;
        newInter2->smallroot = false;
        newInter2->direction = +1;
        list.insert(it1+1, {newInter1, newArc, newInter2, newbreakArc});

        return newArc;
    }
    State* prevArc(State* arc){
        vector<State*>::iterator it = std::find(list.begin(), list.end(), arc);
        if (it == list.begin()) return nullptr;
        return *(it - 2);
    }
    State* prevInter(State* arc){
        vector<State*>::iterator it = std::find(list.begin(), list.end(), arc);
        if (it == list.begin()) return nullptr;
        return *(it - 1);
    }
    State* nextArc(State* arc){
        vector<State*>::iterator it = std::find(list.begin(), list.end(), arc);
        if (it+1 == list.end()) return nullptr;
        return *(it + 2);
    }
    State* nextInter(State* arc){
        vector<State*>::iterator it = std::find(list.begin(), list.end(), arc);
        if (it+1 == list.end()) return nullptr;
        return *(it + 1);
    }
    void delArc(State* arc){
        vector<State*>::iterator it = std::find(list.begin(), list.end(), arc);
        vector<State*>::iterator ebeg, eend;
        State* prevarc, *nInter, *nextarc;
        bool newe = true;
        if(it == list.begin()){
            ebeg = it;
            newe = false;
        } else {
            ebeg = it-1;
        }
        eend = it + 1;
        if(eend != list.end()){
            eend ++;
            nextarc = *eend;
        } else {
            newe = false;
        }
        for(auto it1 = ebeg; it1 != eend; it1++){
            freelist.push_back(*it1);
        }
        if(newe) prevarc = *(ebeg - 1);
        list.erase(ebeg, eend);  
        it = std::find(list.begin(), list.end(), prevarc);
        nInter = new State(prevarc->p, nextarc->p);

        int dir = ComputeDirection(prevarc->p, nextarc->p);
        nInter->direction = dir;
        if(dir == 1) {
           nInter->smallroot = false; 
        } else {
           nInter->smallroot = true;
        }

        list.insert(it+1, nInter);
    }
    friend std::ostream& operator<<(std::ostream& os, const StateT&t) {
        for (auto s : t.list){
            os << *s << "->";
        }
        os<<"end";
        return os; // Return the stream
    }

};
struct Event{
    enum EventType{
        site, 
        circle
   };
   EventType type;
   Point2d pos;
   // for site event
   VFace* fp;

   State* s;
   double radius;
   Event(EventType type, const Point2d& p, double ra = 0.0){
        this->type = type;
        pos = p;
        radius = ra;
        s = nullptr;
        fp=nullptr;
   }

   bool operator < (const Event& other){
        if (pos.y < other.pos.y || 
            pos.y == other.pos.y && pos.x > other.pos.x)
            return true;
        return false;
    }
    friend std::ostream& operator<<(std::ostream& os, const Event&e) {
        if(e.type == Event::EventType::circle){
            os << "circle event: @" << e.pos;
        }else {
            os << "site event: @" <<e.pos;
        }
        return os; // Return the stream
    }

};
template<typename T>
T PQpop(vector<T> & q){
    if(q.empty()) std::cerr << "wrong pop\n";
    if(q.empty()) return nullptr;
    auto e = q.back();
    q.pop_back();
    return e;
}
template<typename T>
void PQput(T e, vector<T> & q){
    q.push_back(e);
    std::sort(q.begin(), q.end());
}
double sweepliney;
bool checkConverge(State* l, State* m, State* r, double yl, StateT &t){
    State* lm, *mr;
    lm = t.prevInter(m); 
    mr = t.nextInter(m); 
    std::cout << "converge check: " << *lm <<*m <<*mr;
    if(lm->direction > 0 && mr->direction <= 0){
        return true;
    } else if(lm->direction == 0){
        if(mr->direction > 0) return false;
        if(mr->direction < 0) return true;
    } else if(lm->direction < 0){
        if(mr->direction > 0) return false;
    }
    //The rest needs calculation.
    // here we use slope: dy/dx 
    double dx1, dy1, dx2, dy2;
    dx1 = m->p->sx - l->p->sx;
    dy1 = m->p->sy - l->p->sy;
    dx2 = r->p->sx - m->p->sx;
    dy2 = r->p->sy - m->p->sy;
    double det = dx1 * dy2 - dx2 * dy1;
    if( det == 0.0) return false;
    if( det > 0) return false;
    return true;
}
Event* checkCircleEvent(StateT& t, State* mid){
    //std::cout << "check\n";
    if(mid == nullptr) return nullptr;
    Point2d o;
    double radius;

    State* l = t.prevArc(mid), *r = t.nextArc(mid);
    State* li, *ri; 
    if(l == nullptr || r == nullptr ) return nullptr;
    if(checkConverge(l, mid, r, sweepliney, t) == false) return nullptr;
    li = t.prevInter(mid), ri = t.prevInter(mid);
    std::tie(o,radius) = circumcircle(l->p->sitePoint(), mid->p->sitePoint(), r->p->sitePoint());
    if(radius <= 0.0) {
        return nullptr; 
    }
    else {
        // we have circle event
        o.y -= radius;
        Event* newe = new Event(Event::EventType::circle, o, radius);
        newe->s = mid;
        mid->event = newe;
        
        return newe;
    }
}
void checkAddCircleEvent(State* midarc, StateT& t ,vector<Event*>&q){
    if(midarc == nullptr) return;
    auto e = checkCircleEvent(t, midarc);
    if(e == nullptr) return;
    std::cout <<"add circle event\n" << *e << "\nadd circle event end\n";

    PQput(e, q);
}
void deleteEvent(Event* e, vector<Event*>&q){
    for(int i = 0; i < q.size(); i++){
        if(q[i] == e){
            //delete e;
            q.erase(q.begin()+i);
            // make heap todo
            std::sort(q.begin(), q.end());
            return;
        }
    }
}
void deleteAssociateEvent(State *arc,StateT&t , vector<Event*>&q){
    vector<int> indices;
    vector<Event*> newq;
    State* prev, *next;
    for(int i = 0; i < q.size(); i++){
        if(q[i]->type == Event::circle ){
            prev = t.prevArc(q[i]->s);
            next = t.nextArc(q[i]->s);
            if(prev == arc || next == arc || q[i]->s == arc){
                ;
            }else {
                newq.push_back(q[i]);
            }
        }else {
            if(q[i]->s == arc){
                indices.push_back(i);
            } else {
                newq.push_back(q[i]);
            }
        }
    }
    q.clear();
    for (auto e : newq){
        q.push_back(e);
    }
    return;
}
HalfEdge* createEdgePair(VFace *lf, VFace *rf){
    string name1, name2;
    name1 = rf->name + "-" + lf->name;
    name2 = lf->name + "-" + rf->name;
    HalfEdge* e1, *e2;
    e1 = new HalfEdge(name1);
    e2 = new HalfEdge(name2);
    e1->incident_face = rf;
    rf->elst.push_back(e1);
    e2->incident_face = lf;
    lf->elst.push_back(e2);
    e1->twi = e2;
    e2->twi = e1;
    return e2;
}
Vertex* createVVertex(const string& name, const Point2d& pos){
    auto vp = new Vertex(name, pos.x, pos.y);
    return vp;
}
void HandleSiteEvent(Event* e, StateT& t, vector<Event*>& q){
    //std::cout << "siteEvent\n";
    if(t.list.empty()){
        t.InsertNewArc(e->fp, nullptr);
        std::cout << "insert to empty tree\n"; 
        return;
    } 
    State* prev, *next, *arcabove, *li, *ri;
    Point2d pos = e->fp->sitePoint(); 
    State* arc = t.findAboveArc(pos);
    std::cout << "the above arc is:" << *arc<<"\n";
    arcabove = arc;
    if(arc->event != nullptr){
        deleteEvent(arc->event, q); 
        arc->event = nullptr;
    }
    arc = t.InsertNewArc(e->fp, arc);
    prev = t.prevArc(arc);
    next = t.nextArc(arc);
    li = t.prevInter(arc); 
    ri = t.nextInter(arc);

    HalfEdge *e1, *e2;
    e2 = createEdgePair(arcabove->p, arc->p);
    e1 = e2->twi;
    // information of in mid point
    Point2d po;
    po = arcabove->p->evalxy(e->pos.y, e->pos.x);
    e1->point = po;
    e2->point = po;

    li->edge = e1;
    ri->edge = e2;
    // check circle event
    checkAddCircleEvent(arc, t, q);
    checkAddCircleEvent(prev, t, q);
    checkAddCircleEvent(next, t, q);
}
void HandleCircleEvent(Event* e, StateT& t, vector<Event*>& q){

    State *arc, *prev, *next, *lint, *rint;
    HalfEdge *e11, *e12, *e21 ;
    HalfEdge *e1, *e2, *e3;
    arc = e->s;
    prev = t.prevArc(arc);
    next = t.nextArc(arc);
    lint = t.prevInter(arc);
    rint = t.nextInter(arc);
    e11 = lint->edge;
    e21 = rint->edge;
    //delete

    std::cout <<* prev << *lint << *arc << *rint << *next; 
    std::cout << "delbegin\n";
    t.delArc(arc);
    deleteAssociateEvent(arc, t, q);
    e->pos.y += e->radius;
    std::cout<<"circle center" << *e <<'\n' ;
    Vertex* v = createVVertex(e->pos.tostr(), e->pos);

    // vertex position 
    assert(e11 != nullptr && "what e11");
    assert(e21 != nullptr );
    e11->twi->ori = v;
    e21->twi->ori = v;
    // next and prev for Edge
    e11->nxt = e21->twi;
    e21->twi->prv = e11;

    // next and prev for Edge
    e3 = createEdgePair(prev->p, next->p);
    // position info 
    double dy = 0.001;
    // position
    Point2d po; 
    po.x = prev->p->sx + next->p->sx;
    po.x /= 2;
    po.y = prev->p->sy + next->p->sy;
    po.y /=2;
    e3->point = po;
    e3->twi->point = po;

    e3->twi->ori = v;
    e1 = e11, e2 = e21; 
    State* newInter = t.nextInter(prev);
    newInter->edge = e3->twi;

    // next and prev for Edge
    e3->nxt = e1->twi;
    e1->twi->prv = e3;

    e2->nxt = e3->twi;
    e3->twi->prv = e2;

    // check circle event
    checkAddCircleEvent(prev, t, q); 
    checkAddCircleEvent(next, t, q); 
}
Event* createSiteEvent(VFace* fp){
    Event* e = new Event(Event::EventType::site, fp->sitePoint(), 0.0);
    e->fp = fp;
    return e;
}
bool CompareEventPointer(Event*e1, Event*e2){
    return *e1 < *e2;
}
bool checkrect(const Point2d& p, const Point2d&lb, const Point2d& rt){
    return lb.x <= p.x && p.x <= rt.x &&
           lb.y <= p.y && p.y <= rt.y;
}
Point2d intersectRectRay(const Point2d& center, double dx, double dy, const Point2d& lb, const Point2d& rt){
    Point2d res, r2;
    if(dx == 0.0){
        res.x = center.x;
        if(dy > 0){
            res.y = rt.y; 
        } else if (dy < 0) {
            res.y = lb.y;
        }  else {
            assert(false && "dx == 0 dy == 0");
        }
        return res;
    }
    if(dy == 0.0){
        res.y = center.y;
        if(dx > 0){
            res.x = rt.x;
        } else res.x = lb.x;
        return res;
    } 
    if(dx > 0){
        if(dy > 0){
           res.x = rt.x;
           res.y = (res.x - center.x)*(dy)/dx + center.y;
           r2.y = rt.y; 
           r2.x = (r2.y - center.y) * dx / dy + center.x;
        } else {
            // dy < 0
           res.x = rt.x;
           res.y = (res.x - center.x)*(dy)/dx + center.y;
           r2.y = lb.y; 
           r2.x = (r2.y - center.y) * dx / dy + center.x;
        }

    } else{
        // dx < 0
        if(dy > 0){
           res.x = lb.x;
           res.y = (res.x - center.x)*(dy)/dx + center.y;
           r2.y = rt.y; 
           r2.x = (r2.y - center.y) * dx / dy + center.x;
        }else {
            //dy < 0
           res.x = lb.x;
           res.y = (res.x - center.x)*(dy)/dx + center.y;
           r2.y = lb.y; 
           r2.x = (r2.y - center.y) * dx / dy + center.x;
        }
    }
    if(!checkrect(res, lb, rt) && !checkrect(r2, lb, rt)){
        std::cerr<< "wrong" << res << r2 <<std::endl;
    }
    return checkrect(res, lb, rt) ? res : r2;
}
int onLeftTest(const Point2d& a,const Point2d&b,const Point2d&c){
    double x1, y1, x2, y2;
    x1 = b.x - a.x;
    x2 = c.x - a.x;
    y1 = b.y - a.y;
    y2 = c.y - a.y;
    double det = x1 * y2 - x2 * y1;
    if(det == 0) return 0;
    else if(det > 0) return 1;
    else return -1;
}
void vdprocessnil(HalfEdge* e){
    Point2d lb = {-20,-20}, rt = {20,20};
    double dx, dy;
    int dir = 1;
    Point2d p, newp;
    if(e->ori == nullptr){
        p.x = e->twi->ori->x;
        p.y = e->twi->ori->y;
        dx = p.x - e->point.x ; 
        dy = p.y - e->point.y;
        VFace* fptr = (VFace*) e->incident_face;
        if(onLeftTest(e->point, p, fptr->sitePoint()) > 0){
            dx = -dx;
            dy = -dy;
        }
        newp = intersectRectRay(p, dx, dy, lb, rt);
        e->ori = createVVertex(newp.tostr(), newp);

    } else if (e->twi->ori == nullptr){
        vdprocessnil(e->twi);
    }
}
void vd(vector<Point2d>& sites){
    vector<VFace*> fs;
    vector<Event*> q;
    for(auto site: sites){
        VFace* newface = new VFace("site"+site.tostr());
        newface->setPos(site);
        fs.push_back(newface);
        std::cout << newface->name;
        Event* e = createSiteEvent(newface);
        q.push_back(e);
    }
    std::sort(q.begin(), q.end(),CompareEventPointer);
    for(auto e: q) std::cout <<*e <<'\n';
    StateT t;
    while(!q.empty()){
        auto e = PQpop(q);
        sweepliney = e->pos.y;
        std::cout << *e <<std::endl;
        if(e->type == Event::EventType::site){
            HandleSiteEvent(e, t, q);
        } else if(e->type == Event::EventType::circle){
            HandleCircleEvent(e,t, q);
        } else {
            std::cerr << "wrong type";
        }
        std::cout << t <<std::endl ;
    }
    std::cout << t <<std::endl ;
    // output the result 
    for(auto face: fs){
        std::cout<<face->name <<std::endl;
        for (auto e :face->elst){
            std::cout << *e <<std::endl;
            vdprocessnil(e);
        }
    }
    for(auto face: fs){
        std::cout<<face->name <<std::endl;
        for (auto e :face->elst){
            std::cout << *e <<std::endl;
        }
    }
    string filename = "v.txt";
    std::ofstream f(filename);
    f<<sites.size()<<"\n";
    for (auto p: sites){
        f <<p.x << ' ' << p.y << '\n';
    }
    for(auto face: fs){  
        for (auto e :face->elst){
            f << e->ori->x << ' '
            << e->ori->y << ' '
            << e->twi->ori->x << ' '
            << e->twi->ori->y << '\n';
        }
    }

    return ;


}
void testvd(){
    vector<Point2d> vs = {{-5, 3}, {2,2}, {0,8}, {-2, 5}};
    vd(vs);
}
int main(){
    testvd();
    return 0;
}