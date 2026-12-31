/* Numworld - (c) 2026 Lawrence MEDHURST */
#include <eadk.h>
#include <stdio.h>
#include <string.h>

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Numworld";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

#define RGB(r,g,b) ((eadk_color_t)((((r)&0xF8)<<8)|(((g)&0xFC)<<3)|((b)>>3)))
#define SKIN RGB(236,190,160)
#define SUIT RGB(35,45,75)
#define DARK RGB(50,35,30)
#define BG RGB(20,30,50)
static void box(int x, int y, int w, int h, eadk_color_t c) {
  eadk_display_push_rect_uniform((eadk_rect_t){x, y, w, h}, c);
}
static void text(const char *s, int x, int y, eadk_color_t fg, eadk_color_t bg) {
  eadk_display_draw_string(s, (eadk_point_t){x, y}, false, fg, bg);
}
/* portrait sur une grille 20x24, pixels de 4 */
static void p(int ox, int x, int y, int w, int h, eadk_color_t c) {
  box(ox + 4*x, 50 + 4*y, 4*w, 4*h, c);
}
static void portrait(int who, int ox) {
  p(ox,0,0,20,24, who==1 ? RGB(110,60,90) : RGB(120,150,180));
  p(ox,2,18,16,6, who==1 ? RGB(60,110,190) : SUIT);   /* buste */
  p(ox,8,15,4,4,SKIN);                                /* cou */
  p(ox,5,5,10,11,SKIN); p(ox,6,16,8,1,SKIN);          /* visage */
  p(ox,7,9,2,1,DARK); p(ox,11,9,2,1,DARK);            /* yeux */
  p(ox,9,11,2,2,RGB(210,160,135));                    /* nez */
  if (who == 0) {                                     /* Blum */
    eadk_color_t hat = RGB(25,25,30), mo = RGB(75,55,45);
    p(ox,0,0,20,18,RGB(150,135,110)); p(ox,6,5,8,12,SKIN); p(ox,7,17,6,1,SKIN);
    p(ox,6,1,8,4,hat); p(ox,3,5,14,1,hat); p(ox,6,4,8,1,RGB(70,70,80));  /* chapeau */
    p(ox,5,7,1,4,mo); p(ox,14,7,1,4,mo);
    for (int e = 0; e < 2; e++) { int x = 24 + 28*e;    /* lorgnon fin */
      int gx = ox + x, gy = 82;
      box(gx+2,gy,12,2,0); box(gx+2,gy+10,12,2,0); box(gx,gy+2,2,8,0); box(gx+14,gy+2,2,8,0);
      box(gx+6,gy+4,4,3,DARK); }
    box(ox+40,84,12,2,0);
    p(ox,9,9,2,4,RGB(210,160,135));
    p(ox,7,13,6,1,mo); p(ox,6,14,3,2,mo); p(ox,11,14,3,2,mo); p(ox,5,15,1,2,mo); p(ox,14,15,1,2,mo);
    p(ox,8,18,4,6,0xFFFF); p(ox,9,18,2,2,0); p(ox,7,18,1,4,RGB(70,80,110)); p(ox,12,18,1,4,RGB(70,80,110));
  } else if (who == 1) {                              /* Elisabeth II */
    eadk_color_t hair = RGB(215,215,220);
    p(ox,5,3,10,3,hair); p(ox,3,5,3,9,hair); p(ox,14,5,3,9,hair);
    p(ox,4,13,2,2,hair); p(ox,14,13,2,2,hair);
    p(ox,6,2,8,2,RGB(245,200,50));                    /* couronne */
    p(ox,6,0,1,2,RGB(245,200,50)); p(ox,9,0,2,2,RGB(245,200,50));
    p(ox,13,0,1,2,RGB(245,200,50)); p(ox,9,2,2,1,RGB(200,30,40));
    p(ox,8,14,4,1,RGB(190,40,60));
    for (int i = 0; i < 5; i++) p(ox,6+2*i,(i==0||i==4)?17:18,1,1,0xFFFF);
  } else {                                            /* Kennedy */
    eadk_color_t hair = RGB(130,75,35);
    p(ox,5,2,11,4,hair); p(ox,8,1,8,1,hair); p(ox,4,4,2,6,hair);
    p(ox,14,6,2,4,hair);
    p(ox,8,14,5,1,0xFFFF);                            /* sourire */
    p(ox,7,18,6,4,0xFFFF); p(ox,9,19,2,5,RGB(180,30,40));
  }
}

static const char *names[3] = {"Leon Blum", "Elisabeth II", "J. F. Kennedy"};
static const char *bonus[3] = {"Nourriture +1", "Colons moins chers", "Savoir +1"};

#define W 40
#define H 24
#define NU 24
enum {COLON, ECLAIREUR, SOLDAT, OUVRIER, ARCHER, CAVALIER, CANON};
static int militaire(int t) { return t == SOLDAT || t >= ARCHER; }
typedef struct { uint8_t x, y, type, moves, alive, owner; } Unit;
typedef struct { uint8_t x, y, built, lvl; } City; /* lvl 0..2, rayon = lvl+1 */
static Unit un[NU];
static City ci[3], rc[2]; /* rc.built = 1 : ville rivale debout */
static int who[2]; /* dirigeants rivaux */
static int rtech[2], rsci[2], rfood[2]; /* rtech : troupes debloquees, 0 a 3 */
static uint8_t bld[H][W]; /* 1 grenier 2 atelier 3 biblio 4 caserne */
static int known, pending, zc = -1, fx, fy; /* zc : ville en cours de placement */
static int libre; /* 1 : curseur libre, en (fx, fy) */
enum {AGRI, OUTIL, ECRIT, ARMES, CARTE, FUSEE, ROUE, IRRIG, METALL, MEDEC, IMPRIM, AVION};
static int has(int t) { return known >> t & 1; }
static uint8_t seen[H][W], imp[H][W]; /* 1 ferme, 2 mine */
static int ncity, food, metal, sci, turn, leader, sel, T = 16, camx, camy;

static unsigned hash(int x, int y) {
  unsigned v = (unsigned)x*374761393u + (unsigned)y*668265263u;
  v = (v ^ (v >> 13)) * 1274126177u;
  return v ^ (v >> 16);
}
static uint8_t ter[H][W]; /* 0 plaine 1 foret 2 montagne 3 eau */
static unsigned seed;
static int terrain(int x, int y) {
  return (x < 0 || y < 0 || x >= W || y >= H) ? 3 : ter[y][x];
}
/* bruit lisse de 0 a 255 */
static int noise(int x, int y, int s, int salt) {
  int gx = x/s, gy = y/s, a = x%s, b = y%s;
  int n00 = hash(gx+salt, gy)&255, n10 = hash(gx+1+salt, gy)&255;
  int n01 = hash(gx+salt, gy+1)&255, n11 = hash(gx+1+salt, gy+1)&255;
  return ((n00*(s-a) + n10*a)*(s-b) + (n01*(s-a) + n11*a)*b) / (s*s);
}
static void carve(int x, int y, int tx, int ty) { /* passage a pied */
  while (x != tx || y != ty) {
    if (x != tx) x += tx > x ? 1 : -1; else y += ty > y ? 1 : -1;
    if (ter[y][x] == 3) ter[y][x] = 0;
  }
}
static void generate(void) {
  seed = eadk_random();
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    int h = (noise(x,y,6,seed%9973)*3 + noise(x,y,3,seed%7919+50)) / 4;
    int f = noise(x,y,4,seed%6007+200);
    ter[y][x] = h < 95 ? 3 : h > 170 ? 2 : f > 145 ? 1 : 0;
  }
  ter[12][20] = ter[4][5] = ter[18][34] = 0;
  carve(20,12,5,4); carve(20,12,34,18);
}
static int cityat(int x, int y) {
  for (int i = 0; i < ncity; i++) if (ci[i].x==x && ci[i].y==y) return i;
  return -1;
}
static int ab(int v) { return v < 0 ? -v : v; }
/* camp proprietaire de la case : 0 vous, 1 et 2 rivaux, -1 libre */
static int zone(int x, int y) {
  for (int i = 0; i < ncity; i++)
    if (ab(x-ci[i].x) <= ci[i].lvl+1 && ab(y-ci[i].y) <= ci[i].lvl+1) return 0;
  for (int i = 0; i < 2; i++)
    if (rc[i].built && ab(x-rc[i].x) <= rc[i].lvl+1 && ab(y-rc[i].y) <= rc[i].lvl+1) return i+1;
  return -1;
}
static const eadk_color_t camp[3] = {RGB(60,90,170), RGB(190,40,150), RGB(235,110,20)};
static int rivalat(int x, int y) {
  for (int i = 0; i < 2; i++) if (rc[i].built && rc[i].x==x && rc[i].y==y) return i;
  return -1;
}
static int unitat(int x, int y) {
  for (int i = 0; i < NU; i++) if (un[i].alive && un[i].x==x && un[i].y==y) return i;
  return -1;
}

/* sprites 8x12 : h casque, s peau, c habit, k noir, t outil */
static const char *spr[7][12] = {
 {"..hhhh..",".hhhhhh.","..sksk..","..ssss..","...ss...",".cccccc.","scccccct","s.cccc.t","..cccc.t","..k..k..","..k..k..",".kk..kk."},
 {"..hhhh..","hhhhhhhh","..sksk..","..ssss..","...ss..t",".cccccct","scccccst","s.cccc.t","..kkkk.t","..c..c..","..c..c..",".kk..kk."},
 {"..hhhh.t",".hhhhhht",".hsksk.t","..ssss.t","...ss..t",".cccccct","scchhcst","s.cccc.t","..cccc..","..c..c..","..c..c..",".kk..kk."},
 {"..hhhh..",".hhhhhh.","..sksktt","..ssss.t","...ss..t",".cccccct","scccccst","s.kkkk.t","..cccc..","..c..c..","..c..c..",".kk..kk."},
 {"..hhhh..",".hhhhhht","..sksk.t","..ssss.t","...ss..t",".cccccst","sccccc.t","s.cccc.t","..cccc.t","..c..ct.","..c..c..",".kk..kk."},
 {"..hh....",".hsk....","..cc...t","..ccc.t.","..scc.kk",".k..kkkk","kkkkkkk.","kkkkkkk.",".kkkkkk.",".k.k.k.k",".k.k.k.k",".k.k.k.k"},
 {"........","........","........","......tt",".....ttt","...tttt.","..tttt..",".ttt....",".cccccc.","cckkcccc","..kkkk..","...kk..."}};

static int cadre(int u, int v) { return u < 2 || u > 13 || v < 2 || v > 13; }

static eadk_color_t pix(int x, int y, int u, int v) {
  int t = terrain(x,y), n = hash(x*16+u, y*16+v) % 16;
  eadk_color_t c;
  if (t == 3) c = ((u + v*3 + x*5) % 11 < 2 && v%4==1) ? RGB(130,185,230) : RGB(30,85+n,165+n);
  else c = RGB(85+n*2, 145+n*2, 60+n);
  if (t == 1) { /* deux sapins */
    for (int k = 0; k < 2; k++) {
      int dx = ab(u - (k ? 11 : 4)), dy = v - (k ? 4 : 1);
      if (dy >= 0 && dy < 9 && dx <= dy/2) c = u < (k ? 11 : 4) ? RGB(45,120,55) : RGB(20,80,40);
      if (dx == 0 && dy >= 9 && dy < 11) c = RGB(90,55,30);
    }
  }
  if (t == 2 && v >= 2 && v < 15 && ab(u-8) <= (v-2)*2/3) {
    c = v < 6 ? RGB(240,245,250) : u < 8 ? RGB(150,140,130) : RGB(95,85,80);
  }
  if (imp[y][x] == 1 && u > 1 && u < 14 && v > 1 && v < 14)
    c = v%3 ? RGB(215,180,60) : RGB(140,100,45);
  if (imp[y][x] == 2) {
    if (u>=4 && u<12 && v>=7 && v<14) c = RGB(35,25,20);
    if (v>=5 && v<7 && u>=3 && u<13) c = RGB(150,100,50);
  }
  if (bld[y][x]) {
    int b = bld[y][x];
    static const eadk_color_t toit[4] = {RGB(225,185,50), RGB(110,110,125), RGB(60,90,180), RGB(160,40,40)};
    static const eadk_color_t mur[3] = {RGB(230,215,180), RGB(165,80,60), RGB(240,240,235)};
    if (v >= 7 && v < 14 && u >= 2 && u < 14) c = mur[leader];
    int sous = leader == 0 ? (v >= 3 && v < 7 && ab(u-8) <= 3 + (v-3)/2 + 1)  /* mansarde */
             : leader == 1 ? (v >= 1 && v < 7 && ab(u-8) <= v)                 /* pignon pointu */
             : (v >= 5 && v < 7 && u >= 1 && u < 15);                         /* toit plat */
    if (sous) c = b == 2 && (u%4) < 2 ? RGB(80,80,95) : toit[b-1];
    if (leader == 2 && u >= 9 && u < 14 && v < 4) c = v%2 ? 0xFFFF : RGB(190,30,40);
    if (leader == 0 && u >= 7 && u < 10 && v < 3) c = u == 7 ? RGB(50,80,170) : u == 8 ? 0xFFFF : RGB(200,35,40);
    if (v >= 10 && v < 14 && u >= 7 && u < 10) c = DARK;
    if (b == 2 && u >= 11 && u < 13 && v < 6) c = DARK;            /* cheminee */
    if (b == 3 && v >= 7 && v < 14 && (u == 4 || u == 12)) c = 0xFFFF; /* colonnes */
    if (b == 4 && u == 3 && v < 7) c = 0xFFFF;                      /* lance */
  }
  if (u < 2 || u > 13 || v < 2 || v > 13) { /* frontieres */
    int z = zone(x, y);
    if (z >= 0 && ((u < 2 && zone(x-1,y) != z) || (u > 13 && zone(x+1,y) != z) ||
                   (v < 2 && zone(x,y-1) != z) || (v > 13 && zone(x,y+1) != z)))
      c = z ? camp[z] : RGB(80,220,255);
  }
  if (zc >= 0 && ab(x-ci[zc].x) <= ci[zc].lvl+1 && ab(y-ci[zc].y) <= ci[zc].lvl+1 && (u == 0 || v == 0))
    c = RGB(245,200,50);
  if (zc >= 0 && x == fx && y == fy && (u < 2 || u > 13 || v < 2 || v > 13)) c = 0xFFFF;
  if (cityat(x,y) >= 0 || rivalat(x,y) >= 0) {
    int nat = cityat(x,y) >= 0 ? leader : who[rivalat(x,y)];
    for (int k = 0; k < 2; k++) { /* maisons */
      int cx = k ? 11 : 4, top = k ? 5 : 2;
      int dy = v - top, dx = ab(u - cx);
      if (nat == 0 && dy >= 1 && dy < 4 && dx <= 2 + dy/2) c = u < cx ? RGB(90,105,140) : RGB(60,75,110);
      if (nat == 1) {
        if (dy >= -1 && dy < 4 && dx <= (dy+1)*3/4) c = RGB(70,60,65);
        if (dy >= -1 && dy < 2 && u == cx+2) c = RGB(140,60,45);
      }
      if (nat == 2 && dy >= 2 && dy < 4 && dx <= 4) c = RGB(185,45,45);
      if (dy >= 4 && dy < 10 && dx <= 3) c = nat == 0 ? RGB(230,215,180) : nat == 1 ? RGB(165,80,60) : RGB(240,240,235);
      if (dy >= 7 && dy < 10 && dx == 0) c = RGB(90,55,30);
      if (dy == 5 && dx == 2) c = RGB(70,110,160);
    }
  }
  int cv = cityat(x,y); /* niveau de la ville : 1 a 3 points */
  if (cv >= 0 && v >= 12 && v < 15)
    for (int k = 0; k <= ci[cv].lvl; k++) if (u >= 2+4*k && u < 5+4*k) c = RGB(245,200,50);
  int rv = rivalat(x,y);
  if (rv >= 0 && v >= 12 && v < 15)
    for (int k = 0; k <= rc[rv].lvl; k++) if (u >= 2+4*k && u < 5+4*k) c = camp[rv+1];
  if (rv >= 0 && v < 6) { /* drapeau rival */
    if (u == 8) c = DARK;
    if (u > 8 && u < 15 && v < 4) c = camp[rv+1];
  }
  for (int i = 0; i < NU; i++) {
    if (!un[i].alive || un[i].x != x || un[i].y != y) continue;
    int su = u - 4, sv = v - 3;
    int nat = un[i].owner ? who[un[i].owner-1] : leader;
    static const eadk_color_t drap[3] = {RGB(50,80,170), RGB(190,30,40), RGB(240,240,240)};
    if (su >= 0 && su < 8 && sv >= 0 && sv < 12) {
      static const eadk_color_t habit[7] = {RGB(220,170,40), RGB(40,120,70), RGB(160,35,40), RGB(60,90,170), RGB(40,120,70), RGB(60,90,170), RGB(90,90,90)};
      static const eadk_color_t coif[7] = {RGB(120,70,30), RGB(80,100,50), RGB(130,135,145), RGB(245,200,40), RGB(150,60,30), RGB(130,135,145), RGB(130,135,145)};
      switch (spr[un[i].type][sv][su]) {
        case 'h': c = un[i].type == SOLDAT ? (nat==0 ? RGB(35,55,140) : nat==1 ? RGB(20,20,22) : RGB(95,105,60)) : coif[un[i].type]; break;
        case 's': c = SKIN; break;
        case 'c': c = un[i].type == SOLDAT ? (nat==0 ? RGB(50,80,170) : nat==1 ? RGB(190,30,40) : RGB(120,125,80))
          : (sv == 5 || sv == 6) ? drap[nat] : habit[un[i].type]; break;
        case 'k': c = DARK; break;
        case 't': c = RGB(190,190,200); break;
      }
    }
    if (un[i].type == SOLDAT) { /* coiffes nationales */
      if (nat == 0 && v == 2 && u >= 6 && u < 10) c = RGB(200,35,40);        /* kepi */
      if (nat == 1 && v < 5 && u >= 6 && u < 10) c = RGB(20,20,22);          /* bonnet a poil */
      if (nat == 2 && v == 5 && u >= 4 && u < 12) c = RGB(75,85,45);         /* casque */
    }
    if (v == 15 && u > 3 && u < 12) c = un[i].owner ? camp[un[i].owner] : 0xFFFF;
    if (i == sel && (u==0 || u==15 || v==0 || v==15)) c = 0xFFFF;
  }
  if (libre && zc < 0 && x == fx && y == fy && cadre(u, v)) c = RGB(245,200,50);
  return c;
}
static void draw_map(void) {
  static eadk_color_t buf[32*32];
  int cols = 320/T, rows = 192/T;
  int suivre = zc < 0 && !libre; /* camera sur l'unite ou sur le curseur */
  camx = (suivre ? un[sel].x : fx) - cols/2;
  camy = (suivre ? un[sel].y : fy) - rows/2;
  if (camx > W-cols) camx = W-cols;
  if (camx < 0) camx = 0;
  if (camy > H-rows) camy = H-rows;
  if (camy < 0) camy = 0;
  for (int r = 0; r < rows; r++) for (int q = 0; q < cols; q++) {
    int x = camx+q, y = camy+r;
    for (int j = 0; j < T; j++) for (int i = 0; i < T; i++)
      buf[j*T+i] = seen[y][x] ? pix(x, y, i*16/T, j*16/T)
        : (libre && x == fx && y == fy && cadre(i*16/T, j*16/T)) ? RGB(245,200,50) : RGB(10,12,20);
    eadk_display_push_rect((eadk_rect_t){q*T, r*T, T, T}, buf);
  }
}
static void reveal(int cx, int cy, int d) {
  for (int y = cy-d; y <= cy+d; y++) for (int x = cx-d; x <= cx+d; x++)
    if (x >= 0 && x < W && y >= 0 && y < H) seen[y][x] = 1;
}
static const char *unames[7] = {"Colon", "Eclaireur", "Soldat", "Ouvrier", "Archer", "Cavalier", "Canon"};
static const int speed[7] = {2, 5, 3, 1, 3, 6, 2};
static int spawn(int type, int x, int y, int owner) {
  for (int i = 0; i < NU; i++) if (!un[i].alive) {
    un[i] = (Unit){x, y, type, speed[type] + (!owner && has(ROUE)), 1, owner};
    if (!owner) sel = i;
    return 1;
  }
  return 0;
}
static void next_unit(void) {
  for (int k = 1; k <= NU; k++) {
    int i = (sel+k) % NU;
    if (un[i].alive && !un[i].owner) { sel = i; return; }
  }
}
/* 1 si l'attaquant gagne ; le perdant disparait */
static int fight(int a, int d) {
  static const int force[7] = {1, 1, 4, 1, 5, 6, 9};
  int fa = force[un[a].type], fd = force[un[d].type];
  if (has(ARMES) && militaire(un[a].type) && !un[a].owner) fa += 2;
  if (has(ARMES) && militaire(un[d].type) && !un[d].owner) fd += 2;
  int c = cityat(un[d].x, un[d].y);
  if (c >= 0) fd += 2 + ci[c].lvl;
  else if (rivalat(un[d].x, un[d].y) >= 0) fd += 2 + rc[rivalat(un[d].x, un[d].y)].lvl;
  int win = (int)(eadk_random() % (fa+fd)) < fa;
  un[win ? d : a].alive = 0;
  return win;
}
/* deplace une unite d'une case ; renvoie un message */
static const char *step(int i, int nx, int ny) {
  Unit *u = &un[i];
  if (nx<0 || nx>=W || ny<0 || ny>=H || terrain(nx,ny)==3) return "Impossible";
  int e = unitat(nx,ny);
  if (e >= 0 && un[e].owner != u->owner) {
    u->moves = 0;
    if (!fight(i,e)) return "Combat perdu";
    return "Combat gagne";
  }
  int cost = (terrain(nx,ny)==1 || terrain(nx,ny)==2) ? 2 : 1;
  u->x = nx; u->y = ny;
  u->moves = u->moves > cost ? u->moves - cost : 0;
  if (militaire(u->type)) {
    int rv = rivalat(nx,ny), c = cityat(nx,ny);
    if (!u->owner && rv >= 0) { rc[rv].built = 0; return "Ville rivale prise !"; }
    if (u->owner && c >= 0) { ci[c] = ci[--ncity]; return "Ville perdue !"; }
  }
  return "";
}
static const char *rivals_turn(void) {
  const char *news = "Tour suivant";
  static const int palier[3] = {60, 120, 250};
  for (int r = 0; r < 2; r++) {
    if (!rc[r].built) continue;
    rsci[r] += 2 + 2*rc[r].lvl;
    rfood[r] += 2 + rc[r].lvl;
    if (rtech[r] < 3 && rsci[r] >= palier[rtech[r]]) {
      rsci[r] -= palier[rtech[r]++];
      news = (const char *[]){"Un rival a des Archers", "Un rival a des Cavaliers", "Un rival a des Canons"}[rtech[r]-1];
    }
    if (rc[r].lvl < 2 && rfood[r] >= (rc[r].lvl ? 90 : 40)) {
      rfood[r] -= rc[r].lvl ? 90 : 40;
      rc[r].lvl++;
    }
    int n = 0;
    for (int i = 0; i < NU; i++) n += un[i].alive && un[i].owner == r+1;
    if (rc[r].built && turn % 5 == 0 && n < 4 + rc[r].lvl && unitat(rc[r].x, rc[r].y) < 0)
      spawn(rtech[r] ? ARCHER + rtech[r] - 1 : SOLDAT, rc[r].x, rc[r].y, r+1);
  }
  for (int i = 0; i < NU; i++) {
    if (!un[i].alive || !un[i].owner) continue;
    int tx = -1, ty = 0, best = turn > 20 ? 999 : 10; /* paix au debut */
    for (int c = 0; c < ncity; c++) {
      int d = ab(ci[c].x-un[i].x) + ab(ci[c].y-un[i].y);
      if (d < best) { best = d; tx = ci[c].x; ty = ci[c].y; }
    }
    for (int k = 0; k < NU; k++) if (un[k].alive && !un[k].owner) {
      int d = ab(un[k].x-un[i].x) + ab(un[k].y-un[i].y);
      if (d < best) { best = d; tx = un[k].x; ty = un[k].y; }
    }
    int pas = un[i].type == CAVALIER ? 3 : un[i].type == CANON ? 1 : 2;
    un[i].moves = pas;
    for (int n = 0; n < pas && tx >= 0 && un[i].alive && un[i].moves; n++) {
      int x = un[i].x, y = un[i].y;
      int nx = x + (tx > x) - (tx < x), ny = y;
      if (nx == x || terrain(nx,y) == 3) { nx = x; ny = y + (ty > y) - (ty < y); }
      if (ny == y && nx == x) break;
      if (terrain(nx,ny) == 3) { nx = x + (int)(eadk_random()%3) - 1; ny = y; }
      int e = unitat(nx,ny);
      if (e >= 0 && un[e].owner == i*0 + un[i].owner) break;
      const char *m = step(i, nx, ny);
      if (m[0] == 'C') news = "Attaque rivale !";
      if (m[0] == 'V') news = m;
    }
  }
  return news;
}
/* ce qu'il y a sous le curseur */
static void decrire(char *s, int n) {
  static const char *sol[4] = {"Plaine", "Foret", "Montagne", "Eau"};
  if (!seen[fy][fx]) { snprintf(s, n, "Curseur: inconnu"); return; }
  int i = unitat(fx, fy);
  const char *quoi = cityat(fx,fy) >= 0 ? (const char *[]){" - Village", " - Ville", " - Metropole"}[ci[cityat(fx,fy)].lvl] : rivalat(fx,fy) >= 0 ? (const char *[]){" - Village rival", " - Ville rivale", " - Metropole rivale"}[rc[rivalat(fx,fy)].lvl] : "";
  snprintf(s, n, "Curseur: %s%s%s%s", sol[terrain(fx,fy)], quoi,
    i < 0 ? "" : un[i].owner ? " - Rival: " : " - ", i < 0 ? "" : unames[un[i].type]);
}
static void hud(const char *msg) {
  char s[64];
  box(0,192,320,48,BG);
  snprintf(s, sizeof s, "T%d Nour.%d Met.%d Sav.%d", turn, food, metal, sci);
  text(s, 4, 194, 0xFFFF, BG);
  if (libre && zc < 0) decrire(s, sizeof s);
  else snprintf(s, sizeof s, "%s (%d pas)", unames[un[sel].type], un[sel].moves);
  text(s, 4, 209, RGB(150,220,150), BG);
  text(msg, 4, 224, RGB(245,200,50), BG);
}
static eadk_key_t wait_key(void) {
  static const eadk_key_t keys[] = {eadk_key_alpha,eadk_key_left, eadk_key_right, eadk_key_up, eadk_key_down,
    eadk_key_ok, eadk_key_exe, eadk_key_back, eadk_key_plus, eadk_key_minus, eadk_key_shift, eadk_key_toolbox};
  static eadk_key_t last;
  static int repete;
  /* en mode curseur, maintenir une fleche repete le deplacement */
  int fleche = last == eadk_key_left || last == eadk_key_right || last == eadk_key_up || last == eadk_key_down;
  for (int t = 0; eadk_keyboard_scan() != 0; t += 10) {
    if (libre && zc < 0 && fleche && t >= (repete ? 60 : 300) &&
        eadk_keyboard_key_down(eadk_keyboard_scan(), last)) { repete = 1; return last; }
    eadk_timing_msleep(10);
  }
  repete = 0;
  for (;;) {
    eadk_keyboard_state_t k = eadk_keyboard_scan();
    for (int i = 0; i < 12; i++)
      if (eadk_keyboard_key_down(k, keys[i])) return last = keys[i];
    eadk_timing_msleep(10);
  }
}
/* menu de ville : unites puis batiments */
static const char *city_menu(int c) {
  static const char *item[11] = {"Colon  (25 nour.)", "Eclaireur (10 met.)", "Soldat (20 met.)", "Ouvrier (15 met.)",
    "Archer (30 met.)", "Cavalier (40 met.)", "Canon (70 met.)",
    "Grenier (30 met.) +3 nour.", "Atelier (30 met.) +3 met.", "Biblio. (30 met.) +3 sav.", "Caserne (25 met.) troupes -10"};
  static const int cost[11] = {25,10,20,15,30,40,70,30,30,30,25};
  static const int req[3] = {OUTIL, ROUE, METALL};
  int l = 0;
  box(0,0,320,240,BG);
  for (;;) {
    char agr[48];
    if (ci[c].lvl < 2) snprintf(agr, sizeof agr, "Agrandir: niveau %d (%d nour.)", ci[c].lvl+2, 50*(ci[c].lvl+1));
    else snprintf(agr, sizeof agr, "Metropole : niveau max");
    for (int i = 0; i < 12; i++) {
      int off = (i >= 4 && i < 7 && !has(req[i-4])) || (i >= 7 && i < 11 && ((ci[c].built >> (i-7) & 1) || !has(i-7)))
             || (i == 11 && ci[c].lvl >= 2);
      text(i < 11 ? item[i] : agr, 30, 12+18*i, off ? RGB(100,100,100) : 0xFFFF, BG);
      text(i == l ? ">" : " ", 12, 12+18*i, RGB(245,200,50), BG);
    }
    eadk_key_t k = wait_key();
    if (k == eadk_key_back) return "";
    if (k == eadk_key_up) l = (l+11)%12;
    if (k == eadk_key_down) l = (l+1)%12;
    if (k != eadk_key_ok && k != eadk_key_exe) continue;
    if (l == 11) {
      if (ci[c].lvl >= 2) return "Niveau maximum";
      if (food < 50*(ci[c].lvl+1)) return "Pas assez de nourriture";
      food -= 50*(ci[c].lvl+1); ci[c].lvl++;
      reveal(ci[c].x, ci[c].y, ci[c].lvl+2);
      return "Ville agrandie !";
    }
    int price = cost[l];
    if (l == 0 && leader == 1) price = 18;
    if ((l == 2 || (l >= 4 && l < 7)) && (ci[c].built & 8)) price -= 10;
    int *stock = l == 0 ? &food : &metal;
    if ((l >= 4 && l < 7 && !has(req[l-4])) || (l >= 7 && !has(l-7))) return "Technologie requise (boite a outils)";
    if (l >= 7 && (ci[c].built >> (l-7) & 1)) return "Deja construit";
    if (*stock < price) return "Pas assez de ressources";
    if (l >= 7) { pending = l-6; return ""; }
    if (!spawn(l, ci[c].x, ci[c].y, 0)) return "Trop d'unites";
    *stock -= price;
    return "Unite creee !";
  }
}
static const char *place(int c) {
  zc = c; fx = ci[c].x; fy = ci[c].y;
  const char *msg = "Choisis une case, OK";
  for (;;) {
    draw_map(); hud(msg);
    eadk_key_t k = wait_key();
    int nx = fx + (k==eadk_key_right) - (k==eadk_key_left);
    int ny = fy + (k==eadk_key_down) - (k==eadk_key_up);
    if (k == eadk_key_back) { zc = -1; return "Construction annulee"; }
    if (nx >= 0 && nx < W && ny >= 0 && ny < H && ab(nx-ci[c].x) <= ci[c].lvl+1 && ab(ny-ci[c].y) <= ci[c].lvl+1) { fx = nx; fy = ny; }
    if (k != eadk_key_ok) continue;
    if (terrain(fx,fy) == 3 || bld[fy][fx] || imp[fy][fx] || cityat(fx,fy) >= 0 || rivalat(fx,fy) >= 0) { msg = "Case occupee ou eau"; continue; }
    bld[fy][fx] = pending;
    ci[c].built |= 1 << (pending-1);
    metal -= pending == 4 ? 25 : 30;
    zc = -1;
    return "Batiment construit !";
  }
}
static const char *tech_menu(void) {
  static const char *item[12] = {"Agriculture 40: grenier", "Outillage 40: mine, atelier, archer", "Ecriture 70: biblio.",
    "Armes 90: caserne", "Cartes 60: vue +2", "Fusee 400: VICTOIRE", "Roue 60: +1 pas, cavalier", "Irrigation 90: ferme +1",
    "Metallurgie 120: mine +1, canon", "Medecine 150: ville +2 nour.", "Imprimerie 160: ville +2 sav.", "Aviation 250: vers Fusee"};
  static const int cost[12] = {40,40,70,90,60,400,60,90,120,150,160,250};
  static const int need[12] = {0, 0, 1<<AGRI, 1<<OUTIL, 0, 1<<AVION | 1<<MEDEC, 1<<OUTIL, 1<<AGRI | 1<<ROUE,
    1<<ARMES, 1<<IRRIG | 1<<ECRIT, 1<<ECRIT, 1<<METALL | 1<<IMPRIM};
  static const uint8_t ordre[12] = {0,1,2,6,4,3,7,8,9,10,11,5};
  int l = 0;
  const char *msg = "OK : rechercher";
  box(0,0,320,240,BG);
  for (;;) {
    char t[48];
    snprintf(t, sizeof t, "TECHNOLOGIES  Savoir %d", sci);
    text(t, 30, 4, RGB(245,200,50), BG);
    for (int i = 0; i < 12; i++) {
      int k = ordre[i];
      eadk_color_t col = has(k) ? RGB(150,220,150) : (known & need[k]) == need[k] ? 0xFFFF : RGB(100,100,100);
      text(item[k], 30, 24+16*i, col, BG);
      text(i == l ? ">" : " ", 12, 24+16*i, RGB(245,200,50), BG);
    }
    box(0,220,320,20,BG);
    text(msg, 12, 222, 0xFFFF, BG);
    eadk_key_t k = wait_key();
    if (k == eadk_key_back || k == eadk_key_toolbox) return "";
    if (k == eadk_key_up) l = (l+11)%12;
    if (k == eadk_key_down) l = (l+1)%12;
    if (k != eadk_key_ok) continue;
    int n = ordre[l];
    if (has(n)) msg = "Deja connue";
    else if ((known & need[n]) != need[n]) {
      int m = 0;
      while (!((need[n] & ~known) >> m & 1)) m++;
      static char why[48];
      snprintf(why, sizeof why, "Avant: %s", item[m]);
      msg = why;
    }
    else if (sci < cost[n]) msg = "Pas assez de savoir";
    else { sci -= cost[n]; known |= 1 << n; msg = "Decouverte !"; if (n == FUSEE) return ""; }
  }
}
static void end_turn(void) {
  turn++;
  for (int i = 0; i < ncity; i++) {
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
      int x = ci[i].x+dx, y = ci[i].y+dy;
      if (x < 0 || x >= W || y < 0 || y >= H) continue;
      int t = terrain(x,y);
      if (t==0 || t==3) food++;
      if (t==1 || t==2) metal++;
    }
    food += 2*ci[i].lvl; metal += 2*ci[i].lvl; sci += 2*ci[i].lvl;
    food += 3*(ci[i].built & 1) + (leader==0) + 2*has(MEDEC);
    sci += 2*has(IMPRIM);
    metal += 3*(ci[i].built >> 1 & 1);
    sci += 1 + 3*(ci[i].built >> 2 & 1) + (leader==2);
  }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (zone(x,y) == 0) {
    if (imp[y][x]==1) food += 2 + has(IRRIG);
    if (imp[y][x]==2) metal += 2 + has(METALL);
  }
  for (int i = 0; i < NU; i++) if (un[i].alive && !un[i].owner) un[i].moves = speed[un[i].type] + has(ROUE);
}

/* --- sauvegarde dans le stockage de la calculatrice (methode non officielle,
   d'apres numworks-extapp-storage de Yaya Cout) --- */
static int erreur; /* 1 en-tete introuvable, 2 stockage introuvable, 3 plein ou abime */
#ifndef STOCKAGE
/* L'en-tete du systeme est en flash, dans le slot qui execute le jeu,
   a 0x10000 ou 0x20000 du debut selon la version. Il donne l'adresse
   du stockage en RAM. */
static char *stockage(uint32_t *taille) {
  uint32_t slot = (uint32_t)&stockage < 0x90400000u ? 0x90000000u : 0x90400000u;
  erreur = 1;
  for (uint32_t d = 0x10000; d <= 0x20000; d += 0x10000) {
    const volatile uint32_t *h = (const volatile uint32_t *)(slot + d);
    if (h[0] != 0xDEC0EDFEu) continue;
    uint32_t p = h[3];
    erreur = 2;
    *taille = h[4];
    if (p < 0x20000000u || p >= 0x24100000u || *taille > 0x20000 || *(uint32_t *)p != 0xEE0BDDBAu) return 0;
    if (*taille > 4 + 42*1024) *taille = 4 + 42*1024; /* ne pas toucher la fin */
    erreur = 0;
    return (char *)p;
  }
  return 0;
}
#endif
#define NOM "numworld.py" /* un script Python : visible dans l'application Python */
#define TITRE "# Sauvegarde Numworld, ne pas modifier\n"
typedef struct {
  uint8_t version, ncity, leader, sel, who[2], rtech[2];
  int32_t known, food, metal, sci, turn, rsci[2], rfood[2];
  Unit un[NU]; City ci[3], rc[2];
  uint8_t carte[H][W]; /* terrain 2 bits, batiment 3, amenagement 2, vu 1 */
} Save;
static Save sv;
/* script : 1 octet d'etat, puis des lignes "#" + 64 chiffres hexa, puis \0 */
#define LIGNES ((sizeof(Save) + 31) / 32)
#define TAILLE_SCRIPT (1 + sizeof TITRE - 1 + 2*sizeof(Save) + 2*LIGNES + 1)
static void ecrire_script(char *d) {
  const uint8_t *o = (const uint8_t *)&sv;
  *d++ = 0; /* pas d'import automatique */
  memcpy(d, TITRE, sizeof TITRE - 1); d += sizeof TITRE - 1;
  for (unsigned i = 0; i < sizeof(Save); i++) {
    if (i % 32 == 0) *d++ = '#';
    *d++ = "0123456789abcdef"[o[i] >> 4];
    *d++ = "0123456789abcdef"[o[i] & 15];
    if (i % 32 == 31 || i == sizeof(Save) - 1) *d++ = '\n';
  }
  *d = 0;
}
static int lire_script(const char *d, unsigned n) {
  uint8_t *o = (uint8_t *)&sv;
  unsigned i = 1, k = 0;
  while (i < n && d[i] != '\n') i++; /* saute le titre */
  for (; i < n && d[i]; i++) {
    int c = d[i], v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
    if (v < 0) continue;
    if (k >= 2*sizeof(Save)) return 0;
    o[k/2] = k % 2 ? o[k/2] | v : v << 4;
    k++;
  }
  return k == 2*sizeof(Save);
}
/* cherche la sauvegarde ; *libre_ptr recoit la fin des donnees */
static char *chercher(char *base, uint32_t taille, char **fin) {
  char *p = base + 4, *trouve = 0;
  *fin = 0;
  while (p + 2 <= base + taille) {
    uint16_t n;
    memcpy(&n, p, 2);
    if (!n) { *fin = p; break; }
    if (n > base + taille - p) break; /* stockage abime */
    if (n >= 2 + sizeof NOM && !memcmp(p+2, NOM, sizeof NOM)) trouve = p;
    p += n;
  }
  return trouve;
}
static void effacer(void) {
  uint32_t t; char *fin, *base = stockage(&t);
  if (!base) return;
  char *p = chercher(base, t, &fin);
  if (!p || !fin) return;
  uint16_t n; memcpy(&n, p, 2);
  memmove(p, p+n, fin - (p+n));
  memset(fin - n, 0, n);
}
static int sauver(void) {
  uint32_t t; char *fin, *base = stockage(&t);
  if (!base) return 0;
  char *vieux = chercher(base, t, &fin);
  erreur = 3;
  if (!fin) return 0;
  uint16_t n = 2 + sizeof NOM + TAILLE_SCRIPT, o = 0;
  if (vieux) memcpy(&o, vieux, 2);
  if (n + 2 > base + t - fin + o) return 0; /* plein : on garde l'ancienne */
  memset(&sv, 0, sizeof sv);
  sv.version = 1; sv.ncity = ncity; sv.leader = leader; sv.sel = sel;
  for (int i = 0; i < 2; i++) { sv.who[i] = who[i]; sv.rtech[i] = rtech[i]; sv.rsci[i] = rsci[i]; sv.rfood[i] = rfood[i]; sv.rc[i] = rc[i]; }
  sv.known = known; sv.food = food; sv.metal = metal; sv.sci = sci; sv.turn = turn;
  memcpy(sv.un, un, sizeof un); memcpy(sv.ci, ci, sizeof ci);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
    sv.carte[y][x] = ter[y][x] | bld[y][x] << 2 | imp[y][x] << 5 | seen[y][x] << 7;
  effacer();
  chercher(base, t, &fin);
  memcpy(fin, &n, 2);
  memcpy(fin+2, NOM, sizeof NOM);
  ecrire_script(fin+2+sizeof NOM);
  memset(fin+n, 0, 2);
  return 1;
}
/* lit la sauvegarde dans sv ; 0 s'il n'y en a pas de valide */
static int lire(void) {
  uint32_t t; char *fin, *base = stockage(&t);
  if (!base) return 0;
  char *p = chercher(base, t, &fin);
  uint16_t n = 0;
  if (p) memcpy(&n, p, 2);
  if (n < 2 + sizeof NOM || !lire_script(p+2+sizeof NOM, n - 2 - sizeof NOM)) return 0;
  return sv.version == 1 && sv.ncity <= 3 && sv.leader < 3 && sv.sel < NU;
}
static void charger(void) {
  ncity = sv.ncity; leader = sv.leader; sel = sv.sel;
  for (int i = 0; i < 2; i++) { who[i] = sv.who[i]; rtech[i] = sv.rtech[i]; rsci[i] = sv.rsci[i]; rfood[i] = sv.rfood[i]; rc[i] = sv.rc[i]; }
  known = sv.known; food = sv.food; metal = sv.metal; sci = sv.sci; turn = sv.turn;
  memcpy(un, sv.un, sizeof un); memcpy(ci, sv.ci, sizeof ci);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    int c = sv.carte[y][x];
    ter[y][x] = c & 3; bld[y][x] = c >> 2 & 7; imp[y][x] = c >> 5 & 3; seen[y][x] = c >> 7;
  }
}
int main(int argc, char *argv[]) {
  int reprise = 0;
  if (lire()) {
    box(0,0,320,240,BG);
    text("NUMWORLD", 120, 60, RGB(245,200,50), BG);
    text("OK : reprendre la partie", 70, 110, 0xFFFF, BG);
    text("Shift : nouvelle partie", 70, 135, 0xFFFF, BG);
    for (;;) {
      eadk_key_t k = wait_key();
      if (k == eadk_key_ok || k == eadk_key_exe) { charger(); reprise = 1; break; }
      if (k == eadk_key_shift) break;
      if (k == eadk_key_back) return 0;
    }
  }
  box(0,0,320,240,BG);
  text("NUMWORLD", 120, 10, RGB(245,200,50), BG);
  text("(c) Lawrence MEDHURST", 85, 222, 0xFFFF, BG);
  while (!reprise) {
    for (int i = 0; i < 3; i++) {
      box(14+106*i-4, 46, 88, 104, i==leader ? RGB(245,200,50) : BG);
      portrait(i, 14+106*i);
    }
    box(0,160,320,50,BG);
    text(names[leader], 14, 164, 0xFFFF, BG);
    text(bonus[leader], 14, 188, RGB(150,220,150), BG);
    eadk_key_t k = wait_key();
    if (k==eadk_key_left) leader = (leader+2)%3;
    else if (k==eadk_key_right) leader = (leader+1)%3;
    else if (k==eadk_key_ok || k==eadk_key_exe) break;
    else if (k==eadk_key_back) return 0;
  }
  if (!reprise) {
    generate();
    int sx = 20, sy = 12;
    spawn(COLON, sx, sy, 0);
    for (int i = 0, n = 0; i < 3; i++) if (i != leader) who[n++] = i;
    for (int i = 0; i < 2; i++) {
      int x = i ? 34 : 5, y = i ? 18 : 4;
      rc[i] = (City){x, y, 1};
      spawn(SOLDAT, x, y, i+1);
    }
    reveal(sx, sy, 3);
  }
  const char *msg = "OK agir  Shift unite  Alpha curseur";
  for (;;) {
    int mine = 0, col = 0;
    for (int i = 0; i < NU; i++) if (un[i].alive && !un[i].owner) { mine++; col += un[i].type == COLON; }
    int lost = !ncity && !col, won = has(FUSEE) || (!rc[0].built && !rc[1].built);
    if (lost || won) {
      box(0,0,320,240,BG);
      text(won ? "VICTOIRE !" : "DEFAITE", 125, 90, RGB(245,200,50), BG);
      text(names[leader], 110, 120, 0xFFFF, BG);
      effacer();
      wait_key();
      return 0;
    }
    if (!un[sel].alive || un[sel].owner) next_unit();
    draw_map();
    hud(msg);
    eadk_key_t k = wait_key();
    Unit *u = &un[sel];
    int c = cityat(u->x, u->y);
    msg = "";
    if (libre) {
      int i = unitat(fx, fy), v = cityat(fx, fy);
      int amie = i >= 0 && !un[i].owner;
      if (k == eadk_key_alpha) { libre = 0; if (amie) sel = i; continue; }
      if (k == eadk_key_back) { libre = 0; continue; }
      if (k == eadk_key_left || k == eadk_key_right || k == eadk_key_up || k == eadk_key_down) {
        int nx = fx + (k==eadk_key_right) - (k==eadk_key_left);
        int ny = fy + (k==eadk_key_down) - (k==eadk_key_up);
        if (nx >= 0 && nx < W && ny >= 0 && ny < H) { fx = nx; fy = ny; }
        continue;
      }
      if (k == eadk_key_ok) {
        if (v >= 0) { /* menu de ville sans unite sur place */
          int x = fx, y = fy;
          pending = 0;
          msg = city_menu(v);
          if (pending) msg = place(v);
          fx = x; fy = y;
        } else if (amie) { sel = i; libre = 0; }
        else msg = "Rien a choisir ici";
        continue;
      }
      if (k == eadk_key_shift) libre = 0;
    }
    if (k == eadk_key_alpha) { libre = 1; fx = u->x; fy = u->y; msg = "OK choisir  Retour quitter"; continue; }
    if (k == eadk_key_back) { /* quitter en sauvegardant */
      if (!sauver()) { char m[48]; snprintf(m, sizeof m, "Sauvegarde impossible (code %d)", erreur); hud(m); wait_key(); }
      return 0;
    }
    if (k == eadk_key_plus) { if (T < 32) T *= 2; }
    else if (k == eadk_key_minus) { if (T > 8) T /= 2; }
    else if (k == eadk_key_shift) next_unit();
    else if (k == eadk_key_toolbox) msg = tech_menu();
    else if (k == eadk_key_exe) {
      end_turn();
      msg = rivals_turn();
      int mine = 0;
      for (int i = 0; i < NU; i++) mine += un[i].alive && !un[i].owner;
      if (!mine && ncity) spawn(OUVRIER, ci[0].x, ci[0].y, 0);
      if (!un[sel].alive || un[sel].owner) next_unit();
      if (!sauver()) { static char m[48]; snprintf(m, sizeof m, "Sauvegarde impossible (code %d)", erreur); msg = m; }
    }
    else if (k == eadk_key_ok) {
      if (u->type == COLON && c < 0 && ncity < 3) {
        ci[ncity] = (City){u->x, u->y, 0}; ncity++;
        u->alive = 0;
        /* la ville forme aussitot un ouvrier */
        spawn(OUVRIER, ci[ncity-1].x, ci[ncity-1].y, 0);
        msg = "Ville fondee ! OK : menu";
      } else if (c >= 0) {
        pending = 0;
        msg = city_menu(c);
        if (pending) msg = place(c);
      }
      else if (u->type == OUVRIER && !imp[u->y][u->x] && !bld[u->y][u->x] && u->moves) {
        if (terrain(u->x,u->y) != 0 && !has(OUTIL)) { msg = "Mine : il faut Outillage"; continue; }
        imp[u->y][u->x] = terrain(u->x,u->y) == 0 ? 1 : 2;
        u->moves = 0;
        msg = imp[u->y][u->x] == 1 ? "Ferme construite" : "Mine construite";
      } else msg = "Impossible ici";
    } else {
      int nx = u->x + (k==eadk_key_right) - (k==eadk_key_left);
      int ny = u->y + (k==eadk_key_down) - (k==eadk_key_up);
      if (!u->moves) msg = "Plus de pas : EXE";
      else {
        msg = step(sel, nx, ny);
        if (u->alive) reveal(u->x, u->y, (u->type==ECLAIREUR ? 4 : 2) + 2*has(CARTE));
        else next_unit();
      }
    }
  }
}
