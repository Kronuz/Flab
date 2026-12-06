#include <stdlib.h>
#include <stdio.h>
#include <dos.h>
#include <mem.h>
#include <alloc.h>
/* MACROS: ////////////////////////////////////////////////////////////////*/
#define LOW_BYTE(n) (n & 0x00ff)
#define HI_BYTE(n) ((n>>8) & 0x00ff)

#define EtiquetaOn(x,y) etiqueta("",x,y,1)
#define EtiquetaOff() etiqueta("",0,0,2)
#define MakeEtiqueta(s) etiqueta(s,0,0,0)

/* DEFINICIONES: //////////////////////////////////////////////////////////*/
/* Interrupciones:                                                         */
#define TIME_KEEPER_INT 0x1C         /* Interrupcion del reloj de sistema  */
#define KEYBOARD_INT 0x09            /* Interrupcion del teclado           */
/* Puertos:                                                                */
#define KEY_BUFFER 0x60       /* Entrada de las teclas desde el teclado    */
#define KEY_CONTROL 0x61      /* Control del teclado                       */
#define INT_CONTROL 0x20      /* Para resetear el controlador de           */
			      /* interrupciones  (8259)                    */
#define DACDATA  0x3C9        /* Puerto del indice de color de la paleta   */
#define DACREAD  0x3C7        /* Puerto de donde se lee la paleta          */
#define DACWRITE 0x3C8        /* Puerto en donde se cambia la paleta       */
/* Teclado:                                                                */
 /* Make:  Teclas en estado presionado */
 #define MAKE_UP      72      /* Flecha arriba    presionada               */
 #define MAKE_LEFT    75      /* Flecha izquierda presionada               */
 #define MAKE_RIGHT   77      /* Flecha derecha   presionada               */
 #define MAKE_DOWN    80      /* Flecha abajo     presionada               */

 #define MAKE_CTRL    29      /* Tecla CTRL       presionada               */
 #define MAKE_ALT     56      /* Tecla ALT        presionada               */
 #define MAKE_TAB     15      /* Tecla TAB        presionada               */

 #define MAKE_ESC     1       /* Tecla ESC        presionada               */
 #define MAKE_F12     88      /* Tecla F12        presionada               */

 /* Break: Teclas que han sido liberadas */
 #define BREAK_UP     200     /* Flecha arriba    liberada                 */
 #define BREAK_LEFT   203     /* Flecha izquierda liberada                 */
 #define BREAK_RIGHT  205     /* Flecha derecha   liberada                 */
 #define BREAK_DOWN   208     /* Flecha abajo     liberada                 */

 #define BREAK_CTRL   157     /* Tecla CTRL       liberada                 */
 #define BREAK_ALT    184     /* Tecla ALT        liberada                 */
 #define BREAK_TAB    143     /* Tecla TAB        liberada                 */

 #define BREAK_F12    216     /* Tecla F12        liberada                 */

 #define INDEX_UP     0
 #define INDEX_DOWN   1
 #define INDEX_RIGHT  2
 #define INDEX_LEFT   3

 #define INDEX_CTRL   4
 #define INDEX_ALT    5
 #define INDEX_TAB    6
/* Botones:                                                                */
 #define B_OPCIONES 0
 #define B_GUARDAR 1
 #define B_CARGAR 2
 #define B_START 3
 #define B_EXIT 4
 #define B_STOP 5
 #define B_AYUDA 6
 #define B_TERMINA 7
 #define B_ABOUT 8
 #define B_RESTART 9
/* Constantes:                                                             */
#define SPEED 0x4DAE          /* Velocidad del programa:                   */
			      /* El chip de reloj en la computadora es     */
			      /* de una velocidad de: 1.19318Mhz =>        */
			      /* 1.19318Mhz / SPEED = ciclos por segundo   */
			      /* o 119318Hz / SPEED = coclos por segundo   */
#define MAX_GUYS 100          /* No. Maximo de sprites totales <155        */
#define ANCHO_CUARTO 19
#define ALTO_CUARTO 15
#define CELDAS (ANCHO_CUARTO*ALTO_CUARTO)
#define TAM_CUARTO (6+2*CELDAS)
#define NUM_CUARTOS 25        /* Ahora son 25 cuartos      del 0 al 24     */
#define P_PRINCIPAL 1
#define P_OPCIONES 2
#define P_ABOUT 3
#define P_AYUDA 4
#define P_MUERTO 5
#define P_MAIN 6
#define P_GANASTE 7
#define NEGRO 96
#define GRIS 102
#define BLANCO 106
#define METAL 114             /* Definicion de algunos colores en la       */
#define OCRE 135              /* paleta para su uso en PutText por ejemplo */
#define VERDE 147
#define ROJO 160
#define AZUL 179
#define AMARILLO 192
#define FONDO_ETIQUETA 12
#define ELIXIR 84
#define VENENO 85
#define AMULETO 86
#define CORAZON 87
#define ESCUDO 88
#define ESPADA 89
#define BOTAS 90
#define GRILLETE 91
#define VELO 92
#define MAPA_ESCUDO_ANTIGUO 0x10
#define MAPA_SIEMBRA_EQUIPO 0x08
#define MAPA_SIEMBRA_ESCUDOS 0x40
#define MAPA_SIEMBRA_OBJETOS 0x80
#define ENERGIA_MAXIMA 113
#define VIDAS_MAXIMAS 3
/* Definicion de tipos:                                                    */
typedef char p_rec[256][3];   /* Estructura basica de la paleta rgb        */

/* Declaracion de prototipos:                                              */
void carga_mapas(void);       /* Funcion para cargar los mapas desde disco */
void render_mapa(char cuarto);/* Funcion para dibujar un cuarto en virtual */
void acomoda_personajes(void);
void reserva_memoria(void);
void clean_cuarto(char cuarto);
void abre_mapa(char *filename);
void save_mapa(char *filename);
void abre_archivos(void);
void procesa_boton(char boton);
void procesa_comando(char tecla);
void etiqueta(char *texto,int xplus,int yplus, char tipo);
void show_vidas(char vidas,char reset);
void energia(char personaje, char reset);
void Reiniciar(char *filename);
void opciones_muerto(void);
void gemas_completas(char reset);
void kill(char personaje);
void ToMain(void);
void Termina(char error);
void escribe(char *filename, int xx, int yy, char color);
/* Variables globales:                                                     */
const int mccx=6, mccy=8;     /* Donde se encuentra el centro del raton    */
char TERMINADO;
unsigned int banks[480*2];    /* Tabla para localizar si es necesario o no
                                 un cambio de banco.                       */
struct tipos {
  signed int xx_dest, yy_dest;/* Destino del personaje                     */
  signed int xx, yy;          /* Lugar actual del personaje                */
  signed int xx_old, yy_old;  /* Antigua posicion del personaje            */
  unsigned char tipo;         /* Tipo del personaje                        */
  unsigned char energia;      /* Tipo del personaje                        */
  unsigned char cuarto;       /* En que cuarto esta el personaje?          */
  unsigned char existe;       /* existe el personaje en memoria?           */
  unsigned char donde;        /* para donde se dirige este personaje?,     */
  unsigned char vision;       /* hacia donde esta viendo?,                 */
  unsigned char chase;        /* esta persiguiendo al heroe?, y            */
  unsigned char proceso;      /* que esta haciendo en este momento?        */
  unsigned char paleta;
} sinf[MAX_GUYS];
typedef char tam_tipos[(sizeof(tipos)==21)?1:-1];
char gemas[4];
const signed char dir_x[9]={0,0,1,1,1,0,-1,-1,-1};
const signed char dir_y[9]={0,-1,-1,0,1,1,1,0,-1};
int ruta_x, ruta_y, ruta_pos, ruta_largo;
unsigned int p_ruta;
char ruta[CELDAS];
char sinf_0_vidas;
char sinf_0_powr;
char sinf_0_oldcuarto;
signed int sinf_0_oldcuarto_xx;
signed int sinf_0_oldcuarto_yy;
char nueva, salida_ruta, ultima_salida;                   /* Utilizada para saber si cambiar cuarto    */
unsigned char current=0;      /* Indica que personaje se esta procesando   */
static volatile char captura;
char cambio, oldcambio;       /* Tipo de cursor de mouse, y                */
int cursor, oldcursor;        /* posicion donde se encuentra el cursor     */
char procesos, stop;          /* Variables para detener todo               */
char dark;                    /* Grado de oscuridad en el cuarto           */
int curbank;                  /* Banco de video activo              */
volatile unsigned int iq, iq_heroe, iq_etiqueta, iq_hit; /* Cuenta ticks del reloj */
unsigned int p_hit[MAX_GUYS], p_herida[MAX_GUYS], p_piensa[MAX_GUYS];
char herido[MAX_GUYS];/* Cuando golpeo un personaje                */
int mx,my,mb;                 /* Indican la posicion actual y la antigua   */
int mxk=0,myk=0,mbk;          /* posicion del mouse y sus botones          */
int mx_celda,my_celda;        /* Posicion del mouse en celdas de 32x32     */
volatile int raw_key;                  /* Estado del teclado                        */
 /* Tabla de estado de las flechas, CTRL, ALT y TAB                        */
volatile char eje_horizontal;
volatile int key_table[7] = {0,0,0,0,0,0,0};
char MOUSE_ACTIVO=0;          /* es != 0 si el mouse esta instalado        */
char MOUSE=0;                 /* es != 0 si el mouse esta activo           */
char ETIQUETA=0;              /* es != 0 si la etiqueta esta activa        */
char PANTALLA=P_PRINCIPAL;    /* Indica en la pantalla en que estamos      */
char OLDPANTALLA;             /* Indica la pantalla anterior               */
char cuarto;                  /* Cuarto en el que nos encontramos          */
char cuarto_activo;           /* Cuarto en el que nos encontramos          */
char nuevocuarto;             /* Cuarto al que vamos a cambiar             */
p_rec v_paleta;
struct {
  char nombre[20];
  char visible;
  int x;
  int y;
} boton[20];
char boton_pressed;
char font[256][16];           /* Arreglo de un tipo de fuente              */
 char far *sprite1;
 char far *sprite2;
 char far *sprite3;
 char *sprite_alterno[2];
 char far *sprite6;
 char *mapa;
 char *botones;
 char *land;
 char *rock;
 char *tree;
 char *tile;
 char *v_mouse;
 char *logo;

char *barra_fondo;
char *fondo_cache;
char piso, fondo_encima[CELDAS], fondo_variante[CELDAS];
int fondo_indice[8];

#define Cuarto(c) ((c)*TAM_CUARTO)
#define Celda(x,y) ((y)*ANCHO_CUARTO+(x)-1)
#define Capa(c,x,y) mapa[Cuarto(c)+6+2*Celda(x,y)]
#define Objeto(c,x,y) mapa[Cuarto(c)+7+2*Celda(x,y)]
#define EnCuarto(x,y) ((x)>=1&&(x)<=ANCHO_CUARTO&&(y)>=0&&(y)<ALTO_CUARTO)

/* El ultimo byte del encabezado del cuarto 1 guarda el equipo. */
#define EQUIPO_GUARDADO (Cuarto(1)+5)
char Equipo(void) {
  char equipo=mapa[EQUIPO_GUARDADO]&15;
  return equipo>=1&&equipo<=VELO-ESCUDO+1?ESCUDO+equipo-1:0;
}
void Equipa(char equipo) {
  mapa[EQUIPO_GUARDADO]=(mapa[EQUIPO_GUARDADO]&0xF0)|(equipo?equipo-ESCUDO+1:0);
}

char *FondoCelda(int x, int y);
void dibuja_cuarto(void);
void restaura_cuarto(void);
void repinta_actor(void);
void cancela_ruta(void);
void cambia_vision(char personaje);
void renova_sprites(void);
void Ayuda(void);
void Musica(void);
void ApagaAudio(void);
/* Funcion interrupcion para la antigua interrupcion del reloj             */
void interrupt ( *Old_Isr_1Ch)(...);
/* Funcion interrupcion para la antigua interrupcion del teclado           */
void interrupt ( *Old_Isr_09h)(...);
/* Funcion para modificar la velocidad del reloj de la PC                  */
void Speed_PC(int speed) {
	outportb(0x43,0x3C);
	outportb(0x40,LOW_BYTE(speed));
	outportb(0x40,HI_BYTE(speed));
}
/* Funcion que regresa el valor de un numero en forma de cadena */
char *numtostr (unsigned int n) {
  static char s[] = "________h";
  int a, b;
  for (a=7; a>=0; a--) {
    b = n&15;
    s[a] = b<10 ? b+'0' : b+'A'-10;
    n >>= 4;
  }
return s;
}
/* Funcion que contiene los diferentes tipos de error                      */
void ERROR(int err, int n) {
  switch(err) {
    case 1  : printf("\nERROR: No hay memoria: %d!", n); break;
    case 2  : printf("\nERROR: 1 - %d", n); break;
    case 3  : printf("\nERROR: Tarjeta de video no soportada"); break;
    case 4  : printf("\nERROR: Archivo de juego incompleto o no encontrado"); break;
    default : printf("\nError desconocido"); break;
  }
  exit(err);
}
int InitMouse() {
  union REGS regs;
  regs.x.ax = 0x0000;
  int86(0x33, &regs, &regs);
  return(regs.x.ax);
}
void MouseSet(int speed){
if(MOUSE_ACTIVO) {
 asm {
	mov AX, 7
	mov cx, 0
	mov dx, 640
	int 0x33
	mov AX, 8
	mov cx, 0
	mov dx, 480
    int 0x33
    mov AX, 15
    mov cx, speed
    mov dx, speed
    int 0x33
 }
}
}
void SetMouse(int x, int y) {
if(MOUSE_ACTIVO) {
   union REGS r;
      r.x.ax = 4;
      r.x.cx = x;
      r.x.dx = y;
      int86( 0x33, &r, &r );
}
}

void MouseStat(void) {
 if(MOUSE_ACTIVO) {
  union REGS regs;
  regs.x.ax = 0x0003;
  int86(0x33, &regs, &regs);
  mb = regs.x.bx;
  mx = regs.x.cx;
  my = regs.x.dx;
 }
}
/* Funcion para inicializar los bancos de la memoria de video              */
void InitBanks(void) {
  unsigned long pixel=0;
  int y;
  for(y=0;y<480;y++,pixel+=640) {
    banks[y*2]=(unsigned int)(pixel>>16);
    banks[y*2+1]=(unsigned int)pixel;
  }
}
/* Funcion que espera al retazo vertical                                   */
void WaitRetrace(void) {
 while(inp(0x3DA)&0x08);
 while(!(inp(0x3DA)&0x08));
}
/* Funcion para cambiar el banco actual de la memoria de video             */
void ToBank(unsigned int bank) {
  asm {
    mov ax, 0x4F05
    mov bx, 0x0000
    mov dx, bank
    int 0x10
  }
  curbank=bank;
}
/* Funcion para entrar al modo de video SVGA 640x480x256                   */
void SetVGA(void) {
  char estadoh, estadol;
  asm {
    mov	ax, 0x4F02  /* 0x4F02 es el registro de la VESA                    */
    mov	bx, 0x0101  /* 0x101 es la modalidad 640x480 a 256 colores         */
    int	0x10
    mov estadoh, ah
    mov estadol, al
  }
  if(estadol!=0x4F) Termina(3);
  if(estadoh) Termina(3);
  asm {
    mov ax, 0x4F05
    mov bx, 0x0000
    mov dx, 0x0000
    int 0x10
    mov estadoh, ah
    mov estadol, al
  }
  if(estadol!=0x4F) Termina(3);
  if(estadoh) Termina(3);
  curbank=0;
}
/* Funcion para entrar al modo de video Texto 0003h                        */
void SetTxt(void) {
  asm {
    mov	ax,0x0003
    int	0x10
  }
}
/* Cargar la paleta de video a una variable                                */
void readpalette(int inicio, int numero, p_rec paleta) {
  unsigned int i;
  if ((inicio>256) || (inicio<0) || ((inicio+numero)>256)) return;
  for (i=inicio;i<(inicio+numero);i++) {
    asm cli;
    outportb(DACREAD,i);
    paleta[i][0] = inportb(DACDATA);
    paleta[i][1] = inportb(DACDATA);
    paleta[i][2] = inportb(DACDATA);
    asm sti;
  }
}
/* Cargar una paleta en video                                              */
void loadpalette(int inicio, int numero, const p_rec paleta) {
  unsigned int i;
  if ((inicio>256) || (inicio<0) || ((inicio+numero)>256)) return;
  WaitRetrace();
  for (i=inicio;i<(inicio+numero);i++) {
    asm cli;
    outportb(DACWRITE,i);
    outportb(DACDATA,paleta[i][0]);
    outportb(DACDATA,paleta[i][1]);
    outportb(DACDATA,paleta[i][2]);
    asm sti;
  }
}
/* El acarreo en el offset indica que el pixel cruza al banco siguiente. */
char far *PixelVGA(int x, int y) {
  unsigned int fila=banks[y*2+1];
  unsigned int offs=fila+x;
  unsigned int bank=banks[y*2]+(offs<fila);
  if(bank!=curbank) ToBank(bank);
  return (char far *)MK_FP(0xA000,offs);
}
void PPVGA(int x, int y, char color) {
  if((unsigned int)x<640&&(unsigned int)y<480)
    *PixelVGA(x,y)=color;
}
char GPVGA(int x, int y) {
  if((unsigned int)x>=640||(unsigned int)y>=480) return 0;
  return *PixelVGA(x,y);
}
void CopiaVGA(int x, int y, char *pixels, unsigned int n) {
  char far *video=PixelVGA(x,y);
  unsigned int offs=FP_OFF(video);
  if(offs&&n>0u-offs) {
    unsigned int parte=0u-offs;
    memcpy(video,pixels,parte);
    pixels+=parte;
    n-=parte;
    ToBank(curbank+1);
    video=(char far *)MK_FP(0xA000,0);
  }
  memcpy(video,pixels,n);
}
void PutPixel(int x, int y, char color, char donde) {
  if(donde) PPVGA(x,y,color);
  else if((unsigned int)x<32&&(unsigned int)y<480)
    barra_fondo[(y<<5)+x]=color;
}
char GetPixel(int x, int y, char donde) {
  if((unsigned int)x>=640||(unsigned int)y>=480) return 0;
  if(donde) return GPVGA(x,y);
  if(x<32) return barra_fondo[(y<<5)+x];
  return FondoCelda(x>>5,y>>5)[((y&31)<<5)+(x&31)];
}

void print(char *texto,int xplus,int yplus, char color, char fondo, char donde) {
  char far *BIOSfont = (char far *)0xF000FA6EL;
  char far *work_char;
  int y,x,xx,car=0,xxx;
  if(!color) color=BLANCO;
  if(!fondo) fondo=NEGRO;
  while(*texto) {
    work_char = BIOSfont + ((*texto)<<3);
    xxx = car*7;
    for(y = 0; y < 8;y++) {
      xx = 0x80;
      for(x=0; x < 8; x++) {
	if((*work_char & xx)) PutPixel(xxx+xplus+x, yplus+y, color, donde);
	else {if(fondo!=127) PutPixel(xxx+xplus+x, yplus+y, fondo, donde);}
	xx >>= 1;
      }
    work_char++;
    }
  car++;
  texto++;
  }
}
/* Funcion para escribir texto en la pantalla                              */
void PutTxt(char *texto,int xplus,int yplus, char color, char fondo, char donde) {
  int work_char=0;
  int y,x,xx,car=0,xxx;
  while(*texto) {
   if(*texto>=32) {
    xxx = car*10;
    for(y = 0; y < 16;y++) {
      xx = 0x80;
      for(x=0; x < 8; x++) {
	if((font[*texto][y] & xx)) {
	  if(y<=7) PutPixel(xxx+xplus+x, yplus+y, color+y, donde);
	  else if(y==8) PutPixel(xxx+xplus+x, yplus+y, color+7, donde);
	       else PutPixel(xxx+xplus+x, yplus+y, color+(16-y), donde);
	}
	else {if(fondo&&donde) PutPixel(xxx+xplus+x, yplus+y, GetPixel(xxx+xplus+x, yplus+y,0), 1);}
	xx >>= 1;
      }
    work_char++;
    }
   car++;
   }
  texto++;
  }
}
/* Funcion que utiliza el reloj interno de la computadora (18.2 ticks/seg
   para hacer una pausa de tiempo                                          */
void timer(int ticks) {
  unsigned int ahora=iq_hit;
  while((unsigned int)(iq_hit-ahora)<ticks) Musica();
}
/* Funcion que desactiva el raton  */
void MouseOff(void) {
if(MOUSE_ACTIVO&&MOUSE) {
  MOUSE=0;
  int x,y;
  for(y=0;y<32;y++)
   for(x=0;x<32;x++)
    if(v_mouse[(y<<5)+x+oldcursor])PPVGA(x+mxk-mccx,y+myk-mccy,v_mouse[(y<<5)+x+3072]);
}
}
void MouseOn(void) {
  unsigned int offs;
  unsigned int bank;
  unsigned int offi;
  int x,y,xx,yy;
  char colora,colorb;
if(MOUSE_ACTIVO&&(!MOUSE)) {
  MouseStat();
  my_celda=my>>5;
  mx_celda=mx>>5;
  mxk=mx;
  myk=my;
  cursor = cambio<<10;
  oldcursor= cursor;
/* En la siguiente parte se utilizara una mezcla entre el PPVGA y el GPVGA
   para mejorar el rendimiento en velocidad */
   for(y=0;y<32;y++)
    for(x=0;x<32;x++)
     if(v_mouse[(y<<5)+x+cursor]) {
       colora=0;
       colorb=v_mouse[(y<<5)+x+cursor];
       yy=y+my-mccy;
       xx=x+mx-mccx;
       if((xx < 0||xx > 639)||(yy < 0||yy > 479)) goto skip;
       bank = banks[yy<<1];
       offi = banks[(yy<<1)+1];
       asm {
	 cli
	 mov dx, bank
	 mov bx, offi
	 add bx, xx
	 adc dx, 0
	 mov offs, bx
	 cmp dx, curbank
	 je noc
	 mov curbank, dx
	 push 0x4F05
	 pop ax	   /* Para el cambio de bancos en VESA */
	 xor bx, bx
	 int 0x10
       }
       noc:
       asm {
	push 0xA000
	pop es
	mov di, offs
	mov al, [es:di]
	mov colora, al
	mov al, colorb
	stosb
	sti
       }
       skip:
       v_mouse[(y<<5)+x+3072]=colora;
     }
     mxk = mx;
     myk = my;

MOUSE=1;
}
}
/* Funcion que convierte en blanco y negro la pantalla                     */
void ToGray(void) {
unsigned char color;
char r, g, b, q;
    for(color=0;color<=254;color++) {
      outp(DACREAD, color);
      r = inp(DACDATA);
      g = inp(DACDATA);
      b = inp(DACDATA);
      q = (r+g+b)/3+10;
      if(q>63) q=63;
      outp(DACWRITE, color);
      outp(DACDATA,q);
      outp(DACDATA,q);
      outp(DACDATA,q);
    }
}
/* Funcion que hace desaparecer la pantalla                                */
void FadeOut(int v) {
int color;
char r, g, b, q;
MouseOff();
  for(q=0;q<64;q++) {
    for(color=0;color<256;color++) {
      asm cli;
      outp(DACREAD, (char)color);
      r = inp(DACDATA);
      g = inp(DACDATA);
      b = inp(DACDATA);
      if(r>0) r--;
      if(g>0) g--;
      if(b>0) b--;
      outp(DACWRITE, color);
      outp(DACDATA,r);
      outp(DACDATA,g);
      outp(DACDATA,b);
      asm sti;
    }
  if(v!=9) timer(v);
  else WaitRetrace();
  }
}
/* Funcion que hace un fade para la paleta deseada                         */
void FadeIn(int v, const p_rec paleta) {
int color;
char r, g, b, q;
  for(q=0;q<64;q++) {
    for(color=0;color<256;color++) {
      asm cli;
      outp(DACREAD, (char)color);
      r = inp(DACDATA);
      g = inp(DACDATA);
      b = inp(DACDATA);
      if(r<paleta[color][0]) r++;
      if(g<paleta[color][1]) g++;
      if(b<paleta[color][2]) b++;
      if(r>paleta[color][0]) r--;
      if(g>paleta[color][1]) g--;
      if(b>paleta[color][2]) b--;
      outp(DACWRITE, color);
      outp(DACDATA,r);
      outp(DACDATA,g);
      outp(DACDATA,b);
      asm sti;
    }
  if(v!=9) timer(v);
  else WaitRetrace();
  }
}
/* Funcion para dibujar el mouse                                           */
void CapturaPantalla(void);
void MouseStuff(void) {
CapturaPantalla();
Musica();
if((MOUSE_ACTIVO)&&(MOUSE)) {
  unsigned int offs;
  unsigned int bank;
  unsigned int offi;
  int x,y,xx,yy;
  char colora, colorb;
  MouseStat();
  my_celda=my>>5;
  mx_celda=mx>>5;
  if(cambio!=oldcambio) {
    MouseOff();
    MouseOn();
    oldcambio=cambio;
  }
  if((mx!=mxk)||(my!=myk)) {
   EtiquetaOff();
   for(y=0;y<32;y++)
    for(x=0;x<32;x++)
     if(v_mouse[(y<<5)+x+oldcursor])PPVGA(x+mxk-mccx,y+myk-mccy,v_mouse[(y<<5)+x+3072]);
  cursor = cambio<<10;
  oldcursor = cursor;

/* En la siguiente parte se utilizara una mezcla entre el PPVGA y el GPVGA
   para mejorar el rendimiento en velocidad */
   for(y=0;y<32;y++)
    for(x=0;x<32;x++)
     if(v_mouse[(y<<5)+x+cursor]) {
       colora=0;
       colorb=v_mouse[(y<<5)+x+cursor];
       yy=y+my-mccy;
       xx=x+mx-mccx;
       if((xx < 0||xx > 639)||(yy < 0||yy > 479)) goto skip;
       bank = banks[yy<<1];
       offi = banks[(yy<<1)+1];
       asm {
	 mov dx, bank
	 mov bx, offi
	 add bx, xx
	 adc dx, 0
	 mov offs, bx
	 cmp dx, curbank
	 je noc
	 mov curbank, dx
	 push 0x4F05
	 pop ax	   /* Para el cambio de bancos en VESA */
	 xor bx, bx
	 int 0x10
       }
       noc:
       asm {
	push 0xA000
	pop es
	mov di, offs
	mov al, [es:di]
	mov colora, al
	mov al, colorb
	stosb
       }
       skip:
       v_mouse[(y<<5)+x+3072]=colora;
     }
     mxk = mx;
     myk = my;
  }
 }
}
/* Funcion que guartda en un BMP tipo RAW la pantalla de video  */
void save_BMP(char *nombre) {
  FILE *archivo;
  char far *video=(char far *)MK_FP(0xA000,0);
  char cursor_visible=MOUSE, etiqueta_visible=ETIQUETA;
  int banco;
  archivo=fopen(nombre,"wb");
  if(!archivo) return;
  EtiquetaOff();
  MouseOff();
  for(banco=0;banco<5;banco++) {
    ToBank(banco);
    if(banco==4) fwrite(video,1,45056u,archivo);
    else {
      fwrite(video,1,32768u,archivo);
      fwrite((char far *)MK_FP(0xA000,0x8000),1,32768u,archivo);
    }
  }
  fclose(archivo);
  if(cursor_visible) MouseOn();
  if(etiqueta_visible) EtiquetaOn(mx,my-10);
}
void CapturaPantalla(void) {
  if(captura) {
    captura=0;
    save_BMP("SCREEN.RAW");
  }
}
/* Funcion interrupcion que contiene a la nueva interrupcion del reloj
   Esta funcion es ejecutada en cada tick del reloj de la PC               */
void interrupt Autotime(...) {
	if(++iq>3) {
	  iq=0;
	}
	iq_etiqueta++;
	iq_heroe++;
	iq_hit++;
	Old_Isr_1Ch();
}
/* Funcion interrupcion que contiene a la nueva interrupcion del teclado
   Es nuestro nuevo driver del teclado. Se llama cada que se oprime algo   */
void interrupt New_Key_Int(...) {
static int oldraw_key;        /* Antiguo estado del teclado                */

  asm {
    in al, KEY_BUFFER      /* Obtiene la tecla que se presiono             */
    xor ah, ah             /* Poner en cero el byte alto de ax             */
    mov raw_key, ax        /* Guarda la tecla en una variable global       */
    in al, KEY_CONTROL     /* Obtiene el registro de control               */
    mov ah, al
    or al, 0x80            /* Modifica el registro de control y            */
    out KEY_CONTROL, al    /* escribe el nuevo valor en el mismo puerto    */
    mov al, ah           /* Modifica de nuevo el registro de control,    */
			   /* esto resetea el flip-flop del teclado y asi  */
			   /* se indica al hardware que ya se ha procesado */
			   /* la tecla presionada y que esta listo para    */
    out KEY_CONTROL, al    /* recibir una nueva tecla.                     */
    mov al, 0x20           /* Lo siguiente es resetear el controlador de   */
    out INT_CONTROL, al    /* interrupciones                               */
  }
  switch(raw_key) {
    case MAKE_F12:   /* Captura la pantalla si se presiona F12 */
		     if(oldraw_key!=MAKE_F12) {
		       oldraw_key=MAKE_F12;
		       captura=1;
		     }
		     raw_key=0;  /* se libera la tecla */
		     break;

    case MAKE_UP:    /* Se presiona hacia arriba */
		     if(!key_table[INDEX_UP]) eje_horizontal=0;
		     key_table[INDEX_UP] = 1;
		     break;
    case MAKE_DOWN:  /* Se presiona hacia abajo */
		     if(!key_table[INDEX_DOWN]) eje_horizontal=0;
		     key_table[INDEX_DOWN] = 1;
		     break;
    case MAKE_RIGHT: /* Se presiona derecha     */
		     if(!key_table[INDEX_RIGHT]) eje_horizontal=1;
		     key_table[INDEX_RIGHT] = 1;
		     break;
    case MAKE_LEFT:  /* Se presiona izquierda   */
		     if(!key_table[INDEX_LEFT]) eje_horizontal=1;
		     key_table[INDEX_LEFT] = 1;
		     break;
    case MAKE_CTRL:  /* Se presiona CTRL        */
		     key_table[INDEX_CTRL] = 1;
		     break;
    case MAKE_ALT:   /* Se presiona ALT         */
		     key_table[INDEX_ALT] = 1;
		     break;
    case MAKE_TAB:   /* Se presiona TAB         */
		     key_table[INDEX_TAB] = 1;
		     break;
    case BREAK_UP:   /* Se suelta hacia arriba */
		     key_table[INDEX_UP] = 0;
		     break;
    case BREAK_DOWN: /* Se suelta hacia abajo */
		     key_table[INDEX_DOWN] = 0;
		     break;
    case BREAK_RIGHT:/* Se suelta derecha     */
		     key_table[INDEX_RIGHT] = 0;
		     break;
    case BREAK_LEFT: /* Se suelta izquierda   */
		     key_table[INDEX_LEFT] = 0;
		     break;
    case BREAK_CTRL: /* Se suelta CTRL        */
		     key_table[INDEX_CTRL] = 0;
		     break;
    case BREAK_ALT:  /* Se suelta ALT         */
		     key_table[INDEX_ALT] = 0;
		     break;
    case BREAK_TAB:  /* Se suelta TAB         */
		     key_table[INDEX_TAB] = 0;
		     break;
    case BREAK_F12:  /* Se suelta la tecla F12 */
		     oldraw_key=0;
		     raw_key=0;
    default:         break;
  }
}
/* Funcion para dibujar la etiqueta de los botones                         */
/* Si tipo == 0 entonces borra la etiquieta antigua                        */
void etiqueta(char *texto,int xplus,int yplus, char tipo) {
  char far *BIOSfont = (char far *)0xF000FA6EL;
  char far *work_char;
  static int oldx=0;
  static int oldy;
  static char buffer_txt[1280];
  static char buffer[1280];
  int y,x,xx,car=0,xxx;
char UNMOUSE=0;
if(tipo==1) {
if(iq_etiqueta>30) {
 if(!ETIQUETA) {
  if(((mx+9>=xplus)&&(mx<=xplus+160))&&((my+17>=yplus)&&(my<=yplus+8))) {
   if(MOUSE) UNMOUSE=1;
   MouseOff();
  }
  ETIQUETA=1;
  oldx=xplus;
  oldy=yplus;
  for(y = 0; y < 8;y++)
    for(x = 0; x < 160;x++)
      buffer[((y<<7)+(y<<5))+x] = 0;
  for(y = 0; y < 8;y++)
    for(x = 0; x < 160;x++)
      if(buffer_txt[((y<<7)+(y<<5))+x]) buffer[((y<<7)+(y<<5))+x] = GPVGA(x+xplus, y+yplus);
  for(y = 0; y < 8;y++)
    for(x = 0; x < 160;x++)
      if(buffer_txt[((y<<7)+(y<<5))+x]) PPVGA(x+xplus,y+yplus,buffer_txt[((y<<7)+(y<<5))+x]);
 if(UNMOUSE) MouseOn();
 }
}
}
if(tipo==2) {
 if(ETIQUETA) {
  if(((mx+9>=xplus)&&(mx<=xplus+160))&&((my+17>=yplus)&&(my<=yplus+8))) {
   if(MOUSE) UNMOUSE=1;
   MouseOff();
  }
  ETIQUETA=0;
  for(y = 0; y < 8;y++)
    for(x = 0; x < 160;x++)
      if(buffer[((y<<7)+(y<<5))+x]) PPVGA(x+oldx,y+oldy,buffer[((y<<7)+(y<<5))+x]);
  for(y = 0; y < 8;y++)
    for(x = 0; x < 160;x++)
      buffer[((y<<7)+(y<<5))+x] = 0;
 if(UNMOUSE) MouseOn();
 }
}

if(tipo==0) {
    for(y = 0; y < 8;y++)
    for(x = 0; x < 160;x++)
      buffer_txt[((y<<7)+(y<<5))+x] = 0;
  while(*texto) {
    work_char = BIOSfont + ((*texto)<<3);
    xxx = car*8;
    for(y = 0; y < 8;y++) {
      xx = 0x80;
      for(x=0; x < 8; x++) {
	if((*work_char & xx)) buffer_txt[((y<<7)+(y<<5))+(xxx+x)]=NEGRO;
	else buffer_txt[((y<<7)+(y<<5))+(xxx+x)]=FONDO_ETIQUETA;
	xx >>= 1;
      }
    work_char++;
    }
  car++;
  texto++;
  }
}
}

/* Funcion para dibujar un sprite en xx, yy                                  */
/* Selecciona la imagen y sus reflejos una vez por celda. */
char *SpriteFijo(unsigned char tipo, char variante, int &dx, int &dy,
                 char &sombra, char &opaco) {
  char *ptr=0;
  dx=1; dy=32; sombra=0; opaco=0;
  if(tipo>=1&&tipo<=15) {
    int cuadro=tipo;
    sombra=dark;
    switch(tipo) {
      case 3:  if(!variante) { cuadro=11; dy=-32; } break;
      case 12: cuadro=11; if(!variante) { cuadro=3; dy=-32; } break;
      case 6:  if(!variante) { cuadro=9; dx=-1; } break;
      case 9:  if(!variante) { cuadro=6; dx=-1; } break;
      case 7:  if(!variante) { cuadro=10; dx=-1; } break;
      case 11: cuadro=10; if(!variante) { cuadro=7; dx=-1; } break;
      case 10: cuadro=5; dx=-1; break;
      case 13: cuadro=variante?10:7; dx=variante?1:-1; dy=-32; break;
      case 14: cuadro=variante?7:10; dx=variante?1:-1; dy=-32; break;
      case 15: cuadro=12; break;
    }
    ptr=land+(cuadro<<10);
  }
  else if(tipo==31||tipo==32) {
    ptr=land; opaco=1; sombra=(tipo==32)?2:0;
  }
  else if(tipo>=37&&tipo<=52) {
    ptr=rock+((tipo==52?0:tipo-36)<<10);
    sombra=dark;
  }
  else if(tipo>=68&&tipo<=70) {
    ptr=tree+((tipo==68?2:tipo-69)<<10);
    if(tipo==68) { dx=variante?1:-1; dy=-32; }
  }
  else if(tipo==71) { ptr=rock+16384; dx=variante?1:-1; }
  else if(tipo==72) ptr=tile;
  else if(tipo>=116&&tipo<=119) ptr=sprite6+((tipo-116)<<10);
  if(ptr) ptr+=(dx<0?31:0)+(dy<0?992:0);
  return ptr;
}
void CapaFondo(char *dest, unsigned char tipo, char variante) {
  int x,y,dx,dy;
  char sombra,opaco,color;
  char *ptr=SpriteFijo(tipo,variante,dx,dy,sombra,opaco);
  if(!ptr) return;
  for(y=0;y<32;y++)
    for(x=0;x<32;x++) {
      color=ptr[y*dy+x*dx];
      if(opaco||color) dest[(y<<5)+x]=color-sombra;
    }
}
char PixelObjeto(char objeto, int x, int y) {
  static const char dibujo[9][13][14]={
    {".....22......",".....22......","....1111.....","....1331.....",
     "...133331....","..13343331...","..13444431...","..13434431...",
     "..13444431...","..13344331...","...133331....","....1111.....",
     "............."},
    {"....22.......","....22.......","...1111......","...13331.....",
     "....1331.....","...133331....","...134431....","..13344331...",
     "..13433431...","..13444331...","...133331....","....1111.....",
     "............."},
    {"......1......",".....141.....","....14441....","...1433341...",
     "..143333341..",".14334433341.","1433444433341",".14334433341.",
     "..143333341..","...1433341...","....14441....",".....141.....",
     "......1......"},
    {"...11...11...","..1441.1441..",".14334143341.",".14333433341.",
     ".14333333341.","..143333341..","..143333341..","...1433341...",
     "....14341....",".....141.....","......1......",".............",
     "............."},
    {"..111111111..",".14444444441.",".14333333341.",".14334443341.",
     ".14334443341.",".14344444341.",".14334443341.","..143444341..",
     "..143343341..","...1433341...","....14341....",".....141.....",
     "......1......"},
    {"..........14.",".........144.","........1441.",".......1441..",
     "......1441...",".....1441....","....1441.....","...1441......",
     ".22141.......",".2221........","..2231.......",".2321........",
     "1111........."},
    {"..111.111....","..134.143....","..134.143....","..134.143....",
     "..134.143....","..134.143....","..134.143....","..13411431...",
     "..134114331..","..1334113331.","..1333311111.","..111111.....",
     "............."},
    {"...1111111...","..113434311..",".13433333431.",".13311111331.",
     ".131.....131.",".141.....141.","..113111311..","...1334331...",
     "....11311....",".....131.....","....13431....","....13331....",
     ".....111....."},
    {"....11111....","...1433341...","..143343341..","..143343341..",
     ".14334433441.",".14333333341.",".14344433441.","1433333333341",
     "1443334433341",".14333433441.","..144333441..","....11111....",
     "............."}
  };
  static const char colores[9][4]={
    {176,139,183,254}, {223,139,221,253}, {129,139,195,251},
    {144,147,151,250}, {96,102,107,232},
    {96,197,247,246}, {128,132,137,238}, {235,128,136,141}, {228,122,243,241}
  };
  char indice=objeto-ELIXIR,pixel=dibujo[indice][y][x];
  return pixel=='.'?0:colores[indice][pixel-'1'];
}
void CapaObjeto(char *dest, char objeto) {
  int x,y;
  char color;
  for(y=0;y<13;y++)
    for(x=0;x<13;x++) {
      color=PixelObjeto(objeto,x,y);
      if(color) dest[((y+9)<<5)+x+9]=color;
    }
}
void MuestraEquipo(void) {
  int x,y;
  char color,raton=MOUSE,equipo=Equipo();
  MouseOff();
  for(y=0;y<13;y++)
    for(x=0;x<13;x++) {
      color=equipo?PixelObjeto(equipo,x,y):0;
      if(!color) color=barra_fondo[((y+20)<<5)+x+10];
      PPVGA(x+10,y+20,color);
    }
  if(raton) MouseOn();
}
char EsArbol(int x, int y) {
  char tipo;
  if(!EnCuarto(x,y)) return 0;
  tipo=fondo_encima[Celda(x,y)];
  return tipo>=68&&tipo<=70;
}
/* Recorta las esquinas de una copa continua segun sus vecinos. */
char CopaBosque(char *dest, int x, int y, char variante) {
  const char curva[16]={8,6,5,4,3,2,2,1,1,0,0,0,0,0,0,0};
  const char entrante[16]={3,3,2,1,0,0,0,0,0,0,0,0,0,0,0,0};
  const char perfil[16]={0,0,0,1,2,4,5,5,4,3,2,1,0,0,0,0};
  char lados[2]={EsArbol(x-1,y),EsArbol(x+1,y)};
  char filas[2]={EsArbol(x,y-1),EsArbol(x,y+1)};
  int qx,qy,i,j,px,py,bx,by,tx,ty;
  int ox=x*11+y*5+variante,oy=x*7+y*13;
  int cx=3+(ox&3),cy=3+(oy&3),xx,yy;
  char color,sombra,dentro,copa;
  if(!(lados[0]||lados[1]||filas[0]||filas[1])) return 0;
  for(qy=0;qy<2;qy++)
    for(qx=0;qx<2;qx++) {
      dentro=lados[qx]&&filas[qy]&&!EsArbol(x+2*qx-1,y+2*qy-1);
      for(j=0;j<16;j++) {
        bx=lados[qx]?0:3+perfil[j];
        if(!lados[qx]&&!filas[qy]) bx+=curva[j];
        if(dentro) bx=entrante[j];
        py=qy?31-j:j;
        ty=6+((oy+py)&15);
        yy=py-cy;
        for(i=bx;i<16;i++) {
          by=filas[qy]?0:3+perfil[i];
          if(j<by) continue;
          px=qx?31-i:i;
          tx=8+((ox+px)&15);
          color=tree[(ty<<5)+tx];
          if(color<19||color>24) color=21;
          sombra=2;
          xx=px-cx;
          if((unsigned int)xx<22&&(unsigned int)yy<22) {
            copa=tree[(((yy*3)>>1)<<5)+((xx*3)>>1)];
            if(copa>=19&&copa<=24) sombra=copa<22?1:0;
          }
          if((bx&&i<bx+2)||(by&&j<by+2)) sombra+=qy?2:1;
          dest[(py<<5)+px]=color-sombra;
        }
      }
    }
  return 1;
}
char *FondoCelda(int x, int y) {
  int indice=Celda(x,y), slot=((y&1)<<2)+(x&3);
  char *dest=fondo_cache+(slot<<10);
  int i,j,d,borde,dist,xx,yy,variante;
  if(fondo_indice[slot]!=indice) {
    variante=fondo_variante[indice];
    CapaFondo(dest,piso,0);
    /* El marco oscurece el piso antes de pintar los objetos. */
    if(x==1||x==19||y==0||y==14)
      for(i=0;i<32;i++)
        for(j=0;j<32;j++) {
          xx=(x<<5)+j; yy=(y<<5)+i;
          borde=xx-32;
          if(639-xx<borde) borde=639-xx;
          dist=yy<479-yy?yy:479-yy;
          d=dist<borde?dist:borde;
          if(d<4) dest[(i<<5)+j]-=4-d;
        }
    CapaFondo(dest,Capa(cuarto_activo,x,y),variante&1);
    if(variante&4) CapaFondo(dest,71,(variante>>3)&1);
    if(fondo_encima[indice]>=ELIXIR+36) CapaObjeto(dest,fondo_encima[indice]-36);
    else if(!EsArbol(x,y)||!CopaBosque(dest,x,y,variante))
      CapaFondo(dest,fondo_encima[indice],(variante>>1)&1);
    fondo_indice[slot]=indice;
  }
  return dest;
}
void CopiaCelda(int x, int y) {
  char *ptr=FondoCelda(x,y);
  int fila;
  for(fila=0;fila<32;fila++) CopiaVGA(x<<5,(y<<5)+fila,ptr+(fila<<5),32);
}
void PutSprite(unsigned char tipo, int xx, int yy,char donde, char celda) {
  int x,y,dx,dy,px=xx*celda,py=yy*celda;
  char sombra,opaco,color,UNMOUSE=0,UNETIQUETA=0;
  char *ptr=SpriteFijo(tipo,rand()%2,dx,dy,sombra,opaco);
  if(tipo!=75&&!ptr) return;
  if(ETIQUETA&&mx+160>=px&&mx<=px+32&&my-2>=py&&my-10<=py+32) {
    UNETIQUETA=1;
    EtiquetaOff();
  }
  if(MOUSE&&mx+26>=px&&mx-6<px+32&&my+24>=py&&my-8<py+32) {
    UNMOUSE=1;
    MouseOff();
  }
  if(tipo==75) {
    if(donde&&EnCuarto(xx,yy)) CopiaCelda(xx,yy);
  }
  else for(y=0;y<32;y++)
    for(x=0;x<32;x++) {
      color=ptr[y*dy+x*dx];
      if(opaco||color) PutPixel(px+x,py+y,color-sombra,donde);
    }
  if(UNMOUSE) MouseOn();
  if(UNETIQUETA) EtiquetaOn(mx,my-10);
}
/* Los dos personajes comparten sus dibujos base con S2 y S3. */
char *FormaActor(char *origen, char tipo, char slot) {
  static char forma[2][1024], anterior_tipo[2];
  static char *anterior[2];
  int x,y,xx,yy;
  char color,*fila=forma[slot];
  if((tipo!=4&&tipo!=5)||sprite_alterno[tipo-4]) return origen;
  if(origen==anterior[slot]&&tipo==anterior_tipo[slot]) return fila;
  anterior[slot]=origen;
  anterior_tipo[slot]=tipo;
  for(y=0;y<32;y++) {
    yy=tipo==4?y:y+2;
    for(x=0;x<32;x++) {
      xx=x;
      if(tipo==4&&y>=5&&y<13) xx=3+((x*13)>>4);
      if(tipo==5&&y>=21) xx=16+((x-16)*5)/4;
      color=0;
      if((unsigned int)xx<32&&yy<32) color=origen[(yy<<5)+xx];
      if(color>=208&&color<=211) color+=tipo==4?8:12;
      else if(tipo==5&&color>=128&&color<=143) color=235-((color-128)>>2);
      else if(tipo==5&&color>=192&&color<=200) color=183+((color-192)>>1);
      *fila++=color;
    }
  }
  return forma[slot];
}
/* Para dibujar un sprite movil en (xx,yy) que habitaba en (x_old,y_old) */
/* Este tipo de sprites se escriben directo a memoria                    */
int movil(int x_old, int y_old, int xx, int yy,
	  char far *tipo, char far *oldtipo, char split, char oldsplit, char paleta, char actor) {
int x,y,nx,ny;
char UNMOUSE=0;
char UNETIQUETA=0;
char color,clase=sinf[actor].tipo,velo=!actor&&Equipo()==VELO;
char reluce=herido[actor]&&(unsigned int)(iq_hit-p_herida[actor])<9;
int nuevo_dx=split?-1:1, viejo_dx=oldsplit?-1:1;
if(tipo==oldtipo) tipo=oldtipo=FormaActor(tipo,clase,0);
else {
  tipo=FormaActor(tipo,clase,0);
  oldtipo=FormaActor(oldtipo,clase,1);
}
if(split) tipo+=31;
if(oldsplit) oldtipo+=31;
  if((((mx+160>=xx)&&(mx-6<xx+32))&&(((my-10)+8>=yy)&&((my-10)<=yy+32)))||
     (((mx+160>=x_old)&&(mx-6<x_old+32))&&(((my-10)+8>=y_old)&&((my-10)<=y_old+32)))) {
    if(ETIQUETA) UNETIQUETA=1;
    EtiquetaOff();
  }
  if((((mx+26>=xx)&&(mx-6<xx+32))&&((my+24>=yy)&&(my-8<yy+32))) ||
    (((mx+26>=x_old)&&(mx-6<x_old+32))&&((my+24>=y_old)&&(my-8<y_old+32)))) {
   if(MOUSE) UNMOUSE=1;
   MouseOff();
  }
 for(y=0;y<32;y++)
   for(x=0;x<32;x++) {
     if(velo&&((x_old+x+y_old+y)&1)) continue;
     if(!oldtipo[(y<<5)+x*viejo_dx]) continue;
     nx=x+x_old-xx; ny=y+y_old-yy;
     if((unsigned int)nx<32&&(unsigned int)ny<32&&tipo[(ny<<5)+nx*nuevo_dx])
       continue;
     if(x_old+x>=32&&x_old+x<640)
       PPVGA(x_old+x,y_old+y,GetPixel(x_old+x,y_old+y,0));
   }
 for(y=0;y<32;y++)
   for(x=0;x<32;x++) {
     if(velo&&((xx+x+yy+y)&1)) continue;
     color=tipo[(y<<5)+x*nuevo_dx];
     if(color&&xx+x>=32&&xx+x<640) {
       if(reluce&&color!=96&&color!=239) color=232;
       else if(color>=208&&color<=211) color+=paleta;
       PPVGA(xx+x,yy+y,color);
     }
   }
 if(UNMOUSE) MouseOn();
 if(UNETIQUETA) EtiquetaOn(mx,my-10);
 return(0);
}
int distancia(int x, int y, int xx, int yy) {
  int dx=abs(x-xx),dy=abs(y-yy);
  return dx>dy?dx:dy;
}
char libre(char sala, int x, int y, char personaje, char terreno=0) {
  unsigned char objeto;
  if(!EnCuarto(x,y)) return 0;
  objeto=Objeto(sala,x,y);
  return !objeto||objeto==personaje+99||(terreno&&objeto>=99)||
         (!personaje&&objeto>=80&&objeto<=VELO);
}
char PasoLibre(char sala, int x, int y, char dir, char personaje, char terreno=0) {
  return (dir&1)&&libre(sala,x+dir_x[dir],y+dir_y[dir],personaje,terreno);
}
enum { RUTA_CELDA, RUTA_VECINO, RUTA_HUIDA };
int Heuristica(int x, int y, int tx, int ty, char modo, int alcance) {
  int dx=abs(x-tx), dy=abs(y-ty);
  if(modo==RUTA_HUIDA) {
    int lejos=dx>dy?dx:dy;
    return lejos<alcance?alcance-lejos:0;
  }
  if(modo==RUTA_VECINO) {
    if(dx) dx--;
    if(dy) dy--;
  }
  return dx+dy;
}
/* A* comparte su espacio de trabajo entre el heroe y los enemigos. */
int BuscaRuta(char personaje, int tx, int ty, char modo, char *camino,
              char terreno=0, int alcance=0) {
  static int costo[CELDAS], abiertos[CELDAS];
  static char padre[CELDAS];
  int i,n=1,indice,origen,x,y,xx,yy,siguiente,mejor,puntos,minimo,nuevo,largo=0;
  int refugio,falta,h;
  char dir,sala=sinf[personaje].cuarto,primero=0;
  if(!EnCuarto(tx,ty)||(modo==RUTA_CELDA&&!libre(sala,tx,ty,personaje,terreno))) return 0;
  origen=refugio=Celda(sinf[personaje].xx,sinf[personaje].yy);
  falta=Heuristica(sinf[personaje].xx,sinf[personaje].yy,tx,ty,modo,alcance);
  for(i=0;i<CELDAS;i++) costo[i]=32767;
  abiertos[0]=origen;
  costo[origen]=0;
  while(n) {
    minimo=32767;
    for(i=0;i<n;i++) {
      indice=abiertos[i];
      puntos=costo[indice]+Heuristica(indice%ANCHO_CUARTO+1,indice/ANCHO_CUARTO,tx,ty,modo,alcance);
      if(puntos<minimo) { minimo=puntos; mejor=i; }
    }
    indice=abiertos[mejor];
    abiertos[mejor]=abiertos[--n];
    x=indice%ANCHO_CUARTO+1; y=indice/ANCHO_CUARTO;
    h=Heuristica(x,y,tx,ty,modo,alcance);
    if(!h) {
      refugio=indice;
      break;
    }
    if(modo==RUTA_HUIDA&&h<falta) {
      refugio=indice;
      falta=h;
    }
    for(dir=1;dir<=7;dir+=2) {
      if(!PasoLibre(sala,x,y,dir,personaje,terreno)) continue;
      xx=x+dir_x[dir]; yy=y+dir_y[dir];
      siguiente=Celda(xx,yy);
      nuevo=costo[indice]+1;
      if(!personaje&&(xx!=tx||yy!=ty)) {
        unsigned char objeto=Objeto(sala,xx,yy);
        if(objeto==VENENO||(objeto>=ESCUDO&&objeto<=VELO&&Equipo())) nuevo+=12;
      }
      if(nuevo<costo[siguiente]) {
        if(costo[siguiente]==32767) abiertos[n++]=siguiente;
        costo[siguiente]=nuevo;
        padre[siguiente]=dir;
      }
    }
  }
  while(refugio!=origen) {
    dir=padre[refugio];
    if(camino) camino[largo]=dir;
    largo++;
    primero=dir;
    refugio-=dir_y[dir]*ANCHO_CUARTO+dir_x[dir];
  }
  return camino?largo:primero;
}
void Destino(char personaje, char dir) {
  sinf[personaje].xx_dest=sinf[personaje].xx+dir_x[dir];
  sinf[personaje].yy_dest=sinf[personaje].yy+dir_y[dir];
}
void cancela_ruta(void) {
  ruta_x=ruta_pos=ruta_largo=0;
  p_ruta=iq_hit-8;
  nueva=salida_ruta=0;
}
char Enemigo(int x, int y) {
  unsigned char objeto;
  if(!EnCuarto(x,y)) return 0;
  objeto=Objeto(cuarto_activo,x,y);
  if(objeto>99&&objeto<99+MAX_GUYS&&sinf[objeto-99].existe==1)
    return objeto-99;
  return 0;
}
/* AdLib: dos canales para musica y uno para los efectos. */
char opl, silencio, compas, efecto_activo, paso_efecto;
unsigned int p_nota, p_efecto;

void OPL(int registro, int valor) {
  int i;
  outportb(0x388,registro);
  for(i=0;i<6;i++) inportb(0x388);
  outportb(0x389,valor);
  for(i=0;i<35;i++) inportb(0x388);
}
void InitAudio(void) {
  int i,estado,estado2;
  OPL(4,0x60);
  OPL(4,0x80);
  estado=inportb(0x388)&0xE0;
  OPL(2,0xFF);
  OPL(4,0x21);
  for(i=0;i<256;i++) inportb(0x388);
  estado2=inportb(0x388)&0xE0;
  OPL(4,0x60);
  OPL(4,0x80);
  opl=(estado==0&&estado2==0xC0);
  if(!opl) return;
  OPL(1,0x20);
  OPL(0xBD,0);
  for(i=0;i<3;i++) {
    OPL(0x20+i,i==2?0x02:0x22);
    OPL(0x23+i,0x21);
    OPL(0x40+i,i==2?0x17:0x28);
    OPL(0x43+i,i==0?0x19:i==1?0x20:0x13);
    OPL(0x60+i,0xC4);
    OPL(0x63+i,0xD4);
    OPL(0x80+i,0x25);
    OPL(0x83+i,0x46);
    OPL(0xE0+i,0);
    OPL(0xE3+i,0);
    OPL(0xC0+i,i==2?8:4);
  }
}
void Nota(char canal, char nota) {
  const unsigned int frecuencia[12]={343,363,385,408,432,458,485,514,544,577,611,647};
  unsigned int f;
  OPL(0xB0+canal,0);
  if(nota) {
    f=frecuencia[nota%12]+((nota/12)<<10);
    OPL(0xA0+canal,f&255);
    OPL(0xB0+canal,0x20+(f>>8));
  }
}
void ApagaAudio(void) {
  if(opl) { Nota(0,0); Nota(1,0); Nota(2,0); }
}
void Sonido(char efecto) {
  if(opl&&!silencio) {
    efecto_activo=efecto;
    paso_efecto=0;
    p_efecto=iq_hit-5;
  }
}
void Musica(void) {
  static const char melodia[32]={
    45,0,48,52,50,48,43,0, 45,0,48,55,53,52,50,0,
    45,0,52,57,55,52,48,0, 50,48,46,43,48,0,45,0
  };
  static const char bajo[8]={21,19,21,22,21,17,22,21};
  static const char efectos[9][4]={
    {0,0,0,0},{47,35,24,0},{36,30,18,0},{43,36,29,0},
    {40,35,28,0},{48,52,57,0},{36,43,0,0},{52,57,64,0},{60,48,30,0}
  };
  if(!opl||silencio) return;
  if((unsigned int)(iq_hit-p_nota)>=18) {
    p_nota=iq_hit;
    Nota(0,melodia[compas]);
    if(!(compas&3)) Nota(1,bajo[compas>>2]);
    compas=(compas+1)&31;
  }
  if(efecto_activo&&(unsigned int)(iq_hit-p_efecto)>=5) {
    p_efecto=iq_hit;
    Nota(2,efectos[efecto_activo][paso_efecto++]);
    if(paso_efecto==4) efecto_activo=0;
  }
}

struct avance {
  int x,y,cont;
} paso[MAX_GUYS];
void PosicionActor(char personaje, int &x, int &y) {
  tipos &e=sinf[personaje];
  if(e.proceso&1) {
    x=paso[personaje].x;
    y=paso[personaje].y;
  }
  else {
    x=e.xx<<5;
    y=e.yy<<5;
  }
}
void golpea(char personaje, char tipo, char reset);
void PierdeVida(void) {
  if(sinf_0_vidas>0) sinf_0_vidas--;
  if(!sinf_0_vidas) { sinf[0].energia=0; opciones_muerto(); }
  else sinf[0].energia=ENERGIA_MAXIMA;
}
void RecogeObjeto(char objeto) {
  tipos &h=sinf[0];
  if(objeto<ELIXIR) {
    gemas[objeto-80]=1;
    Sonido(5);
    return;
  }
  if(objeto==VENENO) {
    Sonido(4);
    if(h.energia<=24) PierdeVida();
    else {
      h.energia-=24;
      herido[0]=1;
      p_herida[0]=iq_hit;
    }
    return;
  }
  Sonido(7);
  if(objeto==ELIXIR) h.energia=h.energia>ENERGIA_MAXIMA-40?ENERGIA_MAXIMA:h.energia+40;
  if(objeto==AMULETO) sinf_0_powr=sinf_0_powr>108?126:sinf_0_powr+18;
  if(objeto==CORAZON&&sinf_0_vidas<VIDAS_MAXIMAS) sinf_0_vidas++;
}
void Combate(char atacante, char victima) {
  tipos &a=sinf[atacante], &v=sinf[victima];
  int dano,ax,ay,vx,vy;
  char equipo=Equipo();
  unsigned char anterior=current;
  PosicionActor(atacante,ax,ay);
  PosicionActor(victima,vx,vy);
  if(a.cuarto!=v.cuarto||distancia(ax,ay,vx,vy)>32) return;
  a.xx_dest=a.xx+(vx>ax)-(vx<ax);
  a.yy_dest=a.yy+(vy>ay)-(vy<ay);
  cambia_vision(atacante);
  Destino(atacante,0);
  if(a.vision!=a.donde) {
    /* Gira antes de golpear. */
    return;
  }
  if((unsigned int)(iq_hit-p_hit[atacante])<(atacante?(a.tipo==4?25:34):15)) return;
  p_hit[atacante]=iq_hit;
  golpea(atacante,1,0);
  Sonido(atacante?2:1);
  dano=atacante?(a.tipo==4?7:4):sinf_0_powr/9;
  if(!victima&&equipo==ESCUDO) dano=(dano+1)/2;
  if(!atacante&&equipo==ESPADA) dano+=5;
  if(!atacante&&equipo==GRILLETE) dano-=3;
  if(dano<1) dano=1;
  if(!atacante&&key_table[INDEX_TAB]) dano=v.energia;
  if(v.energia>dano) {
    v.energia-=dano;
    herido[victima]=1;
    p_herida[victima]=iq_hit;
    if(v.cuarto==cuarto_activo) {
      current=victima;
      repinta_actor();
      current=anterior;
    }
  }
  else if(victima) {
    v.energia=0;
    v.existe=2;
    sinf[0].chase=0;
    Sonido(3);
  }
  else {
    Sonido(4);
    a.chase=0;
    PierdeVida();
  }
}
/* Cobarde, cazador, guardian y errante. */
void seguir_heroe(char curr) {
  tipos &e=sinf[curr];
  int x=e.xx,y=e.yy,xx=sinf[0].xx,yy=sinf[0].yy;
  int lejos=distancia(x,y,xx,yy);
  char dir=0,reciente;
  char timido=e.tipo==3||(e.tipo==5&&(curr&3)==1);
  char velo=Equipo()==VELO;
  if(e.existe!=1||e.proceso) return;
  if((unsigned int)(iq_hit-p_piensa[curr])<8) return;
  p_piensa[curr]=iq_hit;
  Destino(curr,0);
  if(e.cuarto!=cuarto_activo) {
    if(e.chase&&e.cuarto==sinf_0_oldcuarto) {
      dir=BuscaRuta(curr,sinf_0_oldcuarto_xx,sinf_0_oldcuarto_yy,RUTA_CELDA,0);
      if(dir) Destino(curr,dir);
    }
    else e.chase=0;
    return;
  }
  reciente=herido[curr]&&(unsigned int)(iq_hit-p_herida[curr])<240;
  if(!reciente) herido[curr]=0;
  if((timido&&(lejos<=(velo?1:3)||reciente))||(e.tipo==2&&reciente&&e.energia<25)) {
    e.chase=0;
    dir=BuscaRuta(curr,xx,yy,RUTA_HUIDA,0,0,reciente?6:4);
  }
  else if((e.tipo==2&&(lejos<=(velo?2:6)||(velo&&reciente)))||
          (e.tipo==4&&(lejos<=(velo?1:3)||reciente))||
          (e.tipo==5&&!timido&&reciente)) {
    e.chase=1;
    if(lejos==1) Combate(curr,0);
    else dir=BuscaRuta(curr,xx,yy,RUTA_VECINO,0);
  }
  else {
    e.chase=0;
    if(rand()%12==0) dir=1+2*(rand()%4);
  }
  if(dir&&PasoLibre(e.cuarto,x,y,dir,curr)) Destino(curr,dir);
}
const char cuadro_actor[9]={0,1,4,2,3,0,3,2,4};
char *ImagenActor(char actor, char dir) {
  char *hoja=sprite3;
  if(actor==1) hoja=sprite1;
  else if(actor==2||actor==4) hoja=sprite2;
  if(actor>=4&&sprite_alterno[actor-4]) hoja=sprite_alterno[actor-4];
  return hoja+((cuadro_actor[dir]+1)<<10);
}
/* Para renovar los sprites cada vez que iq sea igual a cero              */
void renova_sprites(void) {
char far *ptr;
int x,y;
char split;
if((sinf[current].existe)&&(cuarto==cuarto_activo)) {
  if((sinf[current].proceso==16)||!(sinf[current].proceso&1)) {
   split=sinf[current].donde>=6;
   ptr=ImagenActor(sinf[current].tipo,sinf[current].donde);
   x=sinf[current].xx<<5;
   y=sinf[current].yy<<5;
   if(sinf[current].proceso==16)
     if(cuarto==cuarto_activo) movil(x,y,x,y,ptr+15360,ptr+15360,split,split,sinf[current].paleta,current);
   if((!sinf[current].proceso))
     if(cuarto==cuarto_activo) movil(x,y,x,y,ptr,ptr,split,split,sinf[current].paleta,current);
  }
}
}
/* Funcion para dibujar un sprite mientras golpea */
void golpea(char current, char tipo, char reset) {
static char oldproceso[MAX_GUYS];
char far *ptr;
char split, p;
int x,y;
if(!reset) {
  if(sinf[current].proceso!=16) oldproceso[current]=sinf[current].proceso;
  if(sinf[current].proceso==0||sinf[current].proceso==16) {
     y=sinf[current].yy<<5;
     x=sinf[current].xx<<5;
     split=sinf[current].donde>=6;
     ptr=ImagenActor(sinf[current].tipo,sinf[current].donde);
     if(tipo) {
       if(cuarto==cuarto_activo) movil(x,y,x,y,ptr+15360,ptr,split,split,sinf[current].paleta,current);
       sinf[current].proceso=16;
     }
     else {
       if(cuarto==cuarto_activo) movil(x,y,x,y,ptr,ptr+15360,split,split,sinf[current].paleta,current);
       sinf[current].proceso=oldproceso[current];
     }
  }
}
else for(p=0;p<MAX_GUYS;p++) oldproceso[p]=0;
} /* Termina funcion golpea() */
/* Para mover un sprite de una celda a otra; 'char donde' esta definido por:
		   8 1 2
		   7 S 3   S=Sprite
		   6 5 4                                                  */
int CuadroPaso(int cont) {
  cont=(cont-1)&15;
  if(cont<4) return 5120;
  return (cont>=8&&cont<12)?10240:0;
}
void repinta_actor(void) {
  tipos &e=sinf[current];
  char dir=e.donde, split=dir>=6;
  char *ptr=ImagenActor(e.tipo,dir);
  int x,y;
  PosicionActor(current,x,y);
  if(e.proceso&1) ptr+=CuadroPaso(paso[current].cont);
  else if(e.proceso==16) ptr+=15360;
  movil(x,y,x,y,ptr,ptr,split,split,e.paleta,current);
}
void RefrescaObjeto(int x, int y, char objeto) {
  fondo_encima[Celda(x,y)]=objeto?objeto+36:0;
  fondo_indice[((y&1)<<2)+(x&3)]=-1;
  PutSprite(75,x,y,1,32);
}
void mov_sprites(char reset) {
 char far *ptr;
 static unsigned char carga;
  int x,y,yk,xk,cont,salto;
  char split,dir,equipo;
  unsigned char objeto;
 if(!reset) {
  if(sinf[current].existe) {
   if(((sinf[current].proceso&4)||(sinf[current].proceso&1))&&(!(sinf[current].proceso&2))) {
     dir=sinf[current].donde;
     equipo=current?0:Equipo();
     cont=paso[current].cont;
     if(equipo==GRILLETE&&(++carga&3)==0&&cont<32) return;
     if(!cont) {
       x=sinf[current].xx+dir_x[dir];
       y=sinf[current].yy+dir_y[dir];
       if(!PasoLibre(cuarto,sinf[current].xx,sinf[current].yy,dir,current)||
          (equipo&&Objeto(cuarto,x,y)>=ESCUDO&&Objeto(cuarto,x,y)<=VELO&&
           Objeto(cuarto,sinf[current].xx,sinf[current].yy)!=99)) {
         sinf[current].proceso&=250;
         if(!current) ruta_largo=0;
         return;
       }
       if(!Objeto(cuarto,x,y)) Objeto(cuarto,x,y)=current+99;
       paso[current].y=sinf[current].yy<<5;
       paso[current].x=sinf[current].xx<<5;
     }
     sinf[current].proceso|=1;
     split=dir>=6;
     ptr=ImagenActor(sinf[current].tipo,dir);
     if(cont>=32) {
       paso[current].cont=0;
       sinf[current].proceso&=250;
       x=sinf[current].xx;
       y=sinf[current].yy;
       if(Objeto(cuarto,x,y)==current+99) Objeto(cuarto,x,y)=0;
       x=sinf[current].xx=sinf[current].xx_old=paso[current].x>>5;
       y=sinf[current].yy=sinf[current].yy_old=paso[current].y>>5;
       if(!current&&ruta_pos) ruta_pos--;
       objeto=Objeto(cuarto,x,y);
       Objeto(cuarto,x,y)=current+99;
       if(!current&&objeto>=80&&objeto<=VELO) {
         if(objeto>=ESCUDO) {
           if(equipo) {
             int xx=x-dir_x[dir],yy=y-dir_y[dir];
             Objeto(cuarto,xx,yy)=equipo;
             RefrescaObjeto(xx,yy,equipo);
           }
           Equipa(objeto);
           MuestraEquipo();
         }
         RefrescaObjeto(x,y,0);
         renova_sprites();
         if(objeto>=ESCUDO) Sonido(8);
         else RecogeObjeto(objeto);
       }
     }
     else {
       salto=(equipo==BOTAS&&cont%5==4&&cont<31)?2:1;
       yk=paso[current].y;
       xk=paso[current].x;
       y=paso[current].y+=salto*dir_y[dir];
       x=paso[current].x+=salto*dir_x[dir];
       paso[current].cont=cont+salto;
       if(cuarto==cuarto_activo)
         movil(xk,yk,x,y,ptr+CuadroPaso(cont+salto),ptr+CuadroPaso(cont),
               split,split,sinf[current].paleta,current);
     } /* Termina if(cont<32) */
   } /* Termina if(proceso...) */
  } /* Termina if(existe) */
 } /* Termina el if(!reset) */
 else for(carga=0,x=0;x<MAX_GUYS;x++) {
	paso[x].x=0;
	paso[x].y=0;
	paso[x].cont=0;
 }
} /* Termina funcion mov_sprites() */
/* Para girar un sprite en una misma celda; 'char vision' esta definido por:
		   8 1 2
		   7 S 3   S=Sprite
		   6 5 4                                                   */
void gira_sprites(char reset) {
static char oldproceso[MAX_GUYS];
char far *ptr;
char far *kptr;
int x,y;
char split, ssprite;
char ksplit, kssprite;
char dir=0;
char difa, difb, p=0, q=0;
 if(!reset) {
     if(sinf[current].proceso!=2) oldproceso[current]=sinf[current].proceso;
     if(sinf[current].donde != sinf[current].vision) {
       sinf[current].proceso=2;
       /* Se busca hacia donde es mas cerca girar y el resultado se guarda en dir    */
       /* dir==0 si se debe girar en direccion de las manecillas del reloj, y        */
       /* dir==1 si se debe girar al contrario de las manecillas del reloj.          */
       difa=sinf[current].donde-1;
       difb=sinf[current].vision-1;
       while((7&(difa++))!=sinf[current].vision-1) p++;
       while((7&(difb++))!=sinf[current].donde-1)  q++;
       if(p>q) dir=1;
       if(p==q) dir=rand()%2;

       if(dir) {
	 if(sinf[current].donde==1)            { ksplit=0; kssprite=1; split=1; ssprite=4; }
	  else if(sinf[current].donde==2)      { ksplit=0; kssprite=4; split=0; ssprite=1; }
	   else if(sinf[current].donde==3)     { ksplit=0; kssprite=2; split=0; ssprite=4; }
	    else if(sinf[current].donde==4)    { ksplit=0; kssprite=3; split=0; ssprite=2; }
	     else if(sinf[current].donde==5)   { ksplit=0; kssprite=0; split=0; ssprite=3; }
	      else if(sinf[current].donde==6)  { ksplit=1; kssprite=3; split=0; ssprite=0; }
	       else if(sinf[current].donde==7) { ksplit=1; kssprite=2; split=1; ssprite=3; }
		else if(sinf[current].donde==8){ ksplit=1; kssprite=4; split=1; ssprite=2; }
       }
       else {
	 if(sinf[current].donde==1)            { ksplit=0; kssprite=1; split=0; ssprite=4; }
	  else if(sinf[current].donde==2)      { ksplit=0; kssprite=4; split=0; ssprite=2; }
	   else if(sinf[current].donde==3)     { ksplit=0; kssprite=2; split=0; ssprite=3; }
	    else if(sinf[current].donde==4)    { ksplit=0; kssprite=3; split=0; ssprite=0; }
	     else if(sinf[current].donde==5)   { ksplit=0; kssprite=0; split=1; ssprite=3; }
	      else if(sinf[current].donde==6)  { ksplit=1; kssprite=3; split=1; ssprite=2; }
	       else if(sinf[current].donde==7) { ksplit=1; kssprite=2; split=1; ssprite=4; }
		else if(sinf[current].donde==8){ ksplit=1; kssprite=4; split=0; ssprite=1; }
       }
       if(!split) {
	 if(ssprite==1)          sinf[current].donde = 1;
	  else if(ssprite==4)    sinf[current].donde = 2;
	   else if(ssprite==2)   sinf[current].donde = 3;
	    else if(ssprite==3)  sinf[current].donde = 4;
	     else if(ssprite==0) sinf[current].donde = 5;
       }
       else {
	 if(ssprite==3) sinf[current].donde = 6;
	  else if(ssprite==2) sinf[current].donde = 7;
	   else if(ssprite==4) sinf[current].donde = 8;
       }
       ptr=ImagenActor(sinf[current].tipo,sinf[current].donde);
       kptr=ptr+((kssprite-ssprite)*1024);
       x=sinf[current].xx<<5;
       y=sinf[current].yy<<5;
       if(cuarto==cuarto_activo) movil(x,y,x,y,ptr,kptr,split,ksplit,sinf[current].paleta,current);
     } /* Termina if(donde != vision) */
     if((sinf[current].donde==sinf[current].vision)&&sinf[current].proceso==2)
       sinf[current].proceso=oldproceso[current];
 } /* Termina if(!reset) */
 else for(p=0;p<MAX_GUYS;p++) oldproceso[p]=0;
} /* Termina funcion gira_sprites() */
void ataca(void) {
  int i,dir;
  raw_key=0;
  if(sinf[0].proceso&1) return;
  cancela_ruta();
  dir=sinf[0].donde;
  for(i=0;i<8;i++) {
    char enemigo=Enemigo(sinf[0].xx+dir_x[dir],sinf[0].yy+dir_y[dir]);
    if(enemigo) {
      sinf[0].chase=enemigo;
      return;
    }
    if(++dir>8) dir=1;
  }
}
void enmarca(int x1,int y1,int x2,int y2, int donde, char q, char tipo) {
int xx, yy, i;
  for(xx=x1;xx<x2;xx++)
    for(i=0;i<q;i++) {
     if((xx>=i+x1)&&(xx<x2-i)) {
       if(tipo) PutPixel(xx,y1+i,GetPixel(xx,y1+i,donde)+(q-i),donde);
       else PutPixel(xx,y1+i,GetPixel(xx,y1+i,donde)-(q-i),donde);
     }
    }
  for(yy=y1;yy<y2;yy++) {
    for(i=0;i<q;i++) {
     if((yy>y1+i)&&(yy<(y2-1)-i)) {
       PutPixel(x1+i,yy,GetPixel(x1+i,yy,donde)-(q-i),donde);
       if(tipo) PutPixel((x2-1)-i,yy,GetPixel((x2-1)-i,yy,donde)+(q-i),donde);
       else PutPixel((x2-1)-i,yy,GetPixel((x2-1)-i,yy,donde)-(q-i),donde);
     }
    }
  }
  for(xx=x1;xx<x2;xx++)
    for(i=0;i<q;i++) {
     if((xx>=i+x1)&&(xx<x2-i)) {
       PutPixel(xx,(y2-1)-i,GetPixel(xx,(y2-1)-i,donde)-(q-i),donde);
     }
    }
}
/* Funcion que compara dos cadenas */
strcmp(char *s, char *d) {
int q=0;
  while((*s || *d) && !q) {
     if(*s != *d) q = (int)*s - (int)*d;
     s++;
     d++;
  }
  return(q);
}
/* Funcion que regresa la longitud de una cadena */
int strlen(char *texto) {
 int numero=0;
 while(*texto) {
   texto++;
   numero++;
 }
 return(numero);
}
/* Funcion que copya una cadena en otra cadena  */
void strcpy(char *d, char *s) {
 while(*s) *(d++)=*(s++);
 *d=0;
}
void mensaje(char *texto, char color){
int xx, largo;
largo = (strlen(texto)/7)+1;
for(xx=9-largo;xx<=10+largo;xx++)
  PutSprite(32,xx,7,1,32);
enmarca((9-largo)<<5,224,(11+largo)<<5,256,1,4,1);
PutTxt(texto,((10-largo)<<5),232,VERDE,0,color);
}

void cambia_vision(char current) {
  /* Se indica el camino para llegar al destino en (xx_dest,yy_dest)  */
  if(sinf[current].yy_dest<sinf[current].yy) {
     if(sinf[current].xx_dest<sinf[current].xx) sinf[current].vision=8;
      else if(sinf[current].xx_dest==sinf[current].xx) sinf[current].vision=1;
       else if(sinf[current].xx_dest>sinf[current].xx) sinf[current].vision=2;
  }
  if(sinf[current].yy_dest==sinf[current].yy) {
     if(sinf[current].xx_dest<sinf[current].xx) sinf[current].vision=7;
      else if(sinf[current].xx_dest==sinf[current].xx) sinf[current].proceso&=251;
       else if(sinf[current].xx_dest>sinf[current].xx) sinf[current].vision=3;
  }
  if(sinf[current].yy_dest>sinf[current].yy) {
     if(sinf[current].xx_dest<sinf[current].xx) sinf[current].vision=6;
      else if(sinf[current].xx_dest==sinf[current].xx) sinf[current].vision=5;
       else if(sinf[current].xx_dest>sinf[current].xx) sinf[current].vision=4;
  }
}
/* Funcion para poner en la pantalla las vidas que quedan */
void show_vidas(char vidas,char reset) {
 static char oldvidas=0;
if(!reset) {
 int xx,yy;
 char vida1=239;
 char vida2=239;
 char vida3=239;
 char UNMOUSE=0;
 if(MOUSE) UNMOUSE=1;
 MouseOff();
 if(vidas>=3) vida3=191;
 if(vidas>=2) vida2=191;
 if(vidas>=1) vida1=191;
 if(oldvidas!=vidas) {
 oldvidas=vidas;
 for(yy=0;yy<3;yy++)
   for(xx=0;xx<3;xx++) {
   PPVGA(xx+8,yy+175,vida1);
   PPVGA(xx+16,yy+175,vida2);
   PPVGA(xx+24,yy+175,vida3);
   }
 }
 if(UNMOUSE) MouseOn();
}
else oldvidas=0;
}
/* funcion para matar al heroe  */
void ajusta_sprites(void) {
  tipos &e=sinf[current];
  if(e.proceso||e.existe!=1) return;
  if(e.xx_dest==e.xx&&e.yy_dest==e.yy) return;
  cambia_vision(current);
  if(PasoLibre(cuarto,e.xx,e.yy,e.vision,current)) e.proceso=4;
  else {
    Destino(current,0);
    if(!current) ruta_largo=0;
  }
}

/* Funcion que carga un mapa de bits a pantalla virtual  */
void load_BMP(char *nombre, char paleta, p_rec v_paleta) {
  FILE *archivo=fopen(nombre,"rb");
  char fila[640];
  int y;
  if(!archivo) Termina(4);
  for(y=0;y<480;y++) {
    if(fread(fila,1,sizeof(fila),archivo)!=sizeof(fila)) Termina(4);
    if(paleta) CopiaVGA(0,y,fila,sizeof(fila));
    else memcpy(barra_fondo+(y<<5),fila,32);
  }
  if(paleta&&fread(v_paleta,1,768,archivo)!=768) Termina(4);
  fclose(archivo);
}

char Salida(char sala, int x, int y, char dir, char personaje) {
  const char enlace[9]={0,1,0,3,0,2,0,4,0};
  char destino, vuelta;
  if(!enlace[dir]||
     (dir==1&&y!=0)||(dir==3&&x!=19)||(dir==5&&y!=14)||(dir==7&&x!=1)) return 0;
  destino=mapa[Cuarto(sala)+enlace[dir]];
  if(destino>=NUM_CUARTOS||destino==sala) return 0;
  vuelta=((dir+3)&7)+1;
  if(mapa[Cuarto(destino)+enlace[vuelta]]!=sala) return 0;
  if(dir==1) y=14;
  if(dir==3) x=1;
  if(dir==5) y=0;
  if(dir==7) x=19;
  /* Un personaje puede estar de paso al otro lado. */
  if(Objeto(destino,x,y)) return (unsigned char)Objeto(destino,x,y)>=99?2:0;
  if(Objeto(sala,sinf[personaje].xx,sinf[personaje].yy)==personaje+99)
    Objeto(sala,sinf[personaje].xx,sinf[personaje].yy)=0;
  Objeto(destino,x,y)=personaje+99;
  if(!personaje) {
    ultima_salida=dir;
    sinf_0_oldcuarto_xx=sinf[0].xx;
    sinf_0_oldcuarto_yy=sinf[0].yy;
    nuevocuarto=destino;
    stop=1;
    cancela_ruta();
    sinf[0].chase=0;
    Sonido(6);
  }
  sinf[personaje].cuarto=destino;
  sinf[personaje].xx=sinf[personaje].xx_old=x;
  sinf[personaje].yy=sinf[personaje].yy_old=y;
  Destino(personaje,0);
  return 1;
}

void PutBoton(int x, int y, char tipo, char donde){
 int xx, yy, apagado=0;
 char UNMOUSE=0;
  if(((mx+9>=x)&&(mx<=x+19))&&((my+17>=y)&&(my<=y+18))) {
   if(MOUSE) UNMOUSE=1;
   MouseOff();
  }
 if(tipo==0) apagado=342;
   for(yy=0;yy<18;yy++)
     for(xx=0;xx<19;xx++)
       if(botones[(((yy<<4)+(yy<<1)+yy)+xx)+apagado]) PutPixel(xx+x,yy+y, botones[(((yy<<4)+(yy<<1)+yy)+xx)+apagado], donde);
 if(UNMOUSE) MouseOn();
}
void cortina(void) {
int xx, yy;
  WaitRetrace();
  for(yy=0;yy<480;yy++)
    for(xx=0;xx<160;xx++)
	if(rand()%2) PPVGA(xx<<2,yy,NEGRO);
  for(yy=0;yy<120;yy++)
    for(xx=0;xx<640;xx++)
	if(rand()%2) PPVGA(xx,yy<<2,NEGRO);
}
void cuadro_menu(int x, int y) {
 int xx,yy,xxx=0,yyy=0;
 WaitRetrace();
 if(PANTALLA==P_PRINCIPAL) cortina();
 for(yy=0;yy<320;yy++) {
   for(xx=0;xx<256;xx++){
     PPVGA(xx+(x<<5),yy+(y<<5),tile[(yyy<<5)+xxx]);
     if(++xxx>=32) xxx=0;
   }
   if(++yyy>=32) yyy=0;
 }
 enmarca(x<<5,y<<5,(8+x)<<5,(10+y)<<5,1,4,1);
}

void InitButtons(void) {
char bot;
  for(bot=0;bot<20;bot++) boton[bot].visible=0;
  strcpy(boton[B_OPCIONES].nombre,"Opciones (CTRL+O)");
  boton[B_OPCIONES].x=7;
  boton[B_OPCIONES].y=200;
  strcpy(boton[B_GUARDAR].nombre,"Guardar (CTRL+G)");
  strcpy(boton[B_CARGAR].nombre,"Cargar (CTRL+C)");

  strcpy(boton[B_STOP].nombre,"Cancelar (ESC)");
  boton[B_STOP].x=424;
  boton[B_STOP].y=103;
  strcpy(boton[B_AYUDA].nombre,"Ayuda (F1)");
  boton[B_AYUDA].x=350;
  boton[B_AYUDA].y=360;
  strcpy(boton[B_TERMINA].nombre,"Salir");
  strcpy(boton[B_EXIT].nombre,"Salir del juego");
  strcpy(boton[B_ABOUT].nombre,"Acerca de");
  boton[B_ABOUT].x=404;
  boton[B_ABOUT].y=103;
  strcpy(boton[B_RESTART].nombre,"Reiniciar");
  boton[B_RESTART].x=210;
  boton[B_RESTART].y=150;
  strcpy(boton[B_START].nombre,"Iniciar juego");
  boton[B_START].x=210;
  boton[B_START].y=150;
}
void SetBotones(char set) {
  char bot;
  for(bot=0;bot<20;bot++) boton[bot].visible=0;
  if(set==P_PRINCIPAL) {
    boton[B_OPCIONES].visible=1;
    boton[B_GUARDAR].visible=1;
    boton[B_GUARDAR].x=7;
    boton[B_GUARDAR].y=230;
    boton[B_CARGAR].visible=1;
    boton[B_CARGAR].x=7;
    boton[B_CARGAR].y=260;
  }
  if(set==P_OPCIONES) {
    boton[B_TERMINA].visible=1;
    boton[B_TERMINA].x=210;
    boton[B_TERMINA].y=360;
    boton[B_ABOUT].visible=1;
    boton[B_AYUDA].visible=1;
    boton[B_STOP].visible=1;
    boton[B_RESTART].visible=1;
    boton[B_GUARDAR].visible=1;
    boton[B_GUARDAR].x=210;
    boton[B_GUARDAR].y=180;
    boton[B_CARGAR].visible=1;
    boton[B_CARGAR].x=210;
    boton[B_CARGAR].y=210;
  }
  if(set==P_MAIN) {
    boton[B_EXIT].visible=1;
    boton[B_EXIT].x=210;
    boton[B_EXIT].y=360;
    boton[B_ABOUT].visible=1;
    boton[B_AYUDA].visible=1;
    boton[B_START].visible=1;
    boton[B_CARGAR].visible=1;
    boton[B_CARGAR].x=210;
    boton[B_CARGAR].y=210;
  }
  if(set==P_ABOUT) {
    boton[B_AYUDA].visible=1;
    boton[B_STOP].visible=1;
  }
  if(set==P_MUERTO||set==P_GANASTE) {
    boton[B_RESTART].visible=1;
    boton[B_EXIT].visible=1;
    boton[B_EXIT].x=210;
    boton[B_EXIT].y=360;
    boton[B_AYUDA].visible=1;
    boton[B_ABOUT].visible=1;
    boton[B_CARGAR].visible=1;
    boton[B_CARGAR].x=210;
    boton[B_CARGAR].y=210;
  }
}

void DoButtons(char donde) {
char bot;
  for(bot=0;bot<20;bot++)
    if(boton[bot].visible) {
      if(bot==boton_pressed-1)
	PutBoton(boton[bot].x,boton[bot].y,0, donde);
      else
	PutBoton(boton[bot].x,boton[bot].y,1, donde);
    }
}
void checa_etiqueta(void) {
  char noboton=1;
  int bot;
  for(bot=0;bot<20;bot++)
    if(boton[bot].visible)
     if(((mx>=boton[bot].x)&&(mx<=boton[bot].x+19))&&((my>=boton[bot].y)&&(my<=boton[bot].y+18))) {
       noboton=0;
       if(!ETIQUETA&&iq_etiqueta>30) {
	 MakeEtiqueta(boton[bot].nombre);
	 EtiquetaOn(mx,my-10);
       }
       break;
     }
     if(noboton&&ETIQUETA) {
       EtiquetaOff();
     }
if(noboton) iq_etiqueta=0;
}
void checa_boton(void) {
static char oldboton;
char bot;
oldboton=boton_pressed;
boton_pressed=0;
  for(bot=0;bot<20;bot++)
    if(boton[bot].visible)
     if(((mx>=boton[bot].x)&&(mx<=boton[bot].x+19))&&((my>=boton[bot].y)&&(my<=boton[bot].y+18))) {
       if(ETIQUETA) EtiquetaOff();
       boton_pressed=bot+1;
       break;
     }
if(oldboton!=boton_pressed) DoButtons(1);
}
void escribe_en_menu(char *texto, char opcion) {
 char texto2[2];
 texto2[0]=texto[0];
 texto2[1]=0;
 PutTxt(texto, boton[opcion].x+20,boton[opcion].y+2,OCRE,0,1);
 PutTxt(texto2, boton[opcion].x+20,boton[opcion].y+2,METAL,0,1);
}
void main_head(void) {
 MouseOff();
 EtiquetaOff();
 PANTALLA=P_MAIN;
 if(OLDPANTALLA!=P_MAIN) {
   load_BMP("menu.raw",1,v_paleta);
   FadeIn(0, v_paleta);
   OLDPANTALLA=P_MAIN;
 }
 cuadro_menu(6,3);
 SetBotones(P_MAIN);
 PutTxt("Menu Principal", 230,boton[B_ABOUT].y+2,VERDE,0,1);

 escribe_en_menu("Iniciar juego", B_RESTART);
 escribe_en_menu("Cargar juego", B_CARGAR);

 escribe_en_menu("Salir", B_EXIT);
 escribe_en_menu("Ayuda", B_AYUDA);

 MouseOn();
 DoButtons(1);
}
void main_opciones(void) {
 main_head();
 OLDPANTALLA=PANTALLA;
 while(!NULL) {
   raw_key=0;
   MouseStuff();
   if(mb&1) checa_boton();
   else {
     checa_etiqueta();
     if(boton_pressed) {
       if(boton_pressed!=B_STOP+1) {
	 procesa_boton(boton_pressed);
	 if(boton_pressed==B_STOP+1) break;
       }
       boton_pressed=0;
       DoButtons(1);
     }
   }
   if(raw_key!=1) {
     procesa_comando(raw_key);
     if(raw_key==1) {
       raw_key=0;
       break;
     }
   }
 }
 boton_pressed=0;
 raw_key=0;
 MouseOff();
 EtiquetaOff();
 SetBotones(P_PRINCIPAL);
 load_BMP("fondo.raw",0,v_paleta);
 DoButtons(0);
}

void opciones_head(void) {
 boton_pressed=0;
 DoButtons(1);
 cambio=0;
 MouseOff();
 EtiquetaOff();
 cuadro_menu(6,3);
 SetBotones(P_OPCIONES);
 PutTxt("Opciones", 260,boton[B_ABOUT].y+2,VERDE,0,1);

 escribe_en_menu("Reiniciar juego", B_RESTART);
 escribe_en_menu("Guardar juego", B_GUARDAR);
 escribe_en_menu("Cargar juego", B_CARGAR);

 escribe_en_menu("Salir", B_TERMINA);
 escribe_en_menu("Ayuda", B_AYUDA);

 MouseOn();
 DoButtons(1);
}
void opciones(void) {
 opciones_head();
 gemas_completas(1);
 OLDPANTALLA=PANTALLA;
 PANTALLA=P_OPCIONES;
 while(!NULL) {
   raw_key=0;
   MouseStuff();
   if(mb&1) checa_boton();
   else {
     checa_etiqueta();
     if(boton_pressed) {
       if(boton_pressed==B_STOP+1) break;
       procesa_boton(boton_pressed);
       boton_pressed=0;
       DoButtons(1);
     }
   }
   if(raw_key==MAKE_ESC) break;
   procesa_comando(raw_key);
 }
 raw_key=0;
 SetBotones(P_PRINCIPAL);
 MouseOff();
 EtiquetaOff();
 if(!stop&&!TERMINADO) restaura_cuarto();
 MouseOn();
}
void ganaste_head(void) {
 boton_pressed=0;
 cambio=0;
 MouseOff();
 EtiquetaOff();
 cuadro_menu(6,3);
 SetBotones(P_GANASTE);
 PutTxt("Ganaste!", 260,boton[B_ABOUT].y+2,VERDE,0,1);

 escribe_en_menu("Reiniciar juego", B_RESTART);
 escribe_en_menu("Cargar juego", B_CARGAR);

 escribe_en_menu("Salir", B_EXIT);
 escribe_en_menu("Ayuda", B_AYUDA);

 MouseOn();
 DoButtons(1);
}
void ganaste(void) {
 MouseOff();
 EtiquetaOff();
 cortina();
 mensaje("Has logrado terminar el juego!",242);
 timer(30);
 raw_key=0;
 while((!raw_key)&&(!mb))
 MouseStat();
 boton_pressed=0;
 DoButtons(1);
 cambio=0;
 FadeOut(0);
 load_BMP("MENU.RAW",1,v_paleta);
 FadeIn(0, v_paleta);
 escribe("FINAL.TXT",40,40,METAL);
 timer(30);
 raw_key=0;
 mb=0;
 MouseOn();
 while((!raw_key)&&(!mb))
 MouseStuff();
 ganaste_head();
 OLDPANTALLA=PANTALLA;
 PANTALLA=P_GANASTE;
 while(!NULL) {
   raw_key=0;
   MouseStuff();
   if(mb&1) checa_boton();
   else {
     checa_etiqueta();
     if(boton_pressed) {
       if(boton_pressed!=B_STOP+1) {
	 procesa_boton(boton_pressed);
	 if(boton_pressed==B_STOP+1) break;
       }
       boton_pressed=0;
       DoButtons(1);
     }
   }
   if(raw_key!=1) {
     procesa_comando(raw_key);
     if(raw_key==1) {
       raw_key=0;
       break;
     }
   }
 }
 boton_pressed=0;
 raw_key=0;
 MouseOff();
 EtiquetaOff();
 SetBotones(P_PRINCIPAL);
 load_BMP("fondo.raw",0,v_paleta);
 DoButtons(0);
}
void muerto_head(void) {
 boton_pressed=0;
 DoButtons(1);
 cambio=0;
 MouseOff();
 EtiquetaOff();
 cuadro_menu(6,3);
 SetBotones(P_MUERTO);
 PutTxt("Perdiste!", 260,boton[B_ABOUT].y+2,VERDE,0,1);

 escribe_en_menu("Reiniciar juego", B_RESTART);
 escribe_en_menu("Cargar juego", B_CARGAR);

 escribe_en_menu("Salir", B_EXIT);
 escribe_en_menu("Ayuda", B_AYUDA);

 MouseOn();
 DoButtons(1);
}
void opciones_muerto(void) {
 muerto_head();
 OLDPANTALLA=PANTALLA;
 PANTALLA=P_MUERTO;
 while(!NULL) {
   raw_key=0;
   MouseStuff();
   if(mb&1) checa_boton();
   else {
     checa_etiqueta();
     if(boton_pressed) {
       if(boton_pressed!=B_STOP+1) {
	 procesa_boton(boton_pressed);
	 if(boton_pressed==B_STOP+1) break;
       }
       boton_pressed=0;
       DoButtons(1);
     }
   }
   if(raw_key!=1) {
     procesa_comando(raw_key);
     if(raw_key==1) {
       raw_key=0;
       break;
     }
   }
 }
 boton_pressed=0;
 raw_key=0;
 MouseOff();
 EtiquetaOff();
 SetBotones(P_PRINCIPAL);
 load_BMP("fondo.raw",0,v_paleta);
 DoButtons(0);
}
void Acerca_de(void) {
 int xx,yy;
 boton_pressed=0;
 DoButtons(1);
 cambio=0;
 MouseOff();
 EtiquetaOff();
 gemas_completas(1);
 cuadro_menu(6,3);
 OLDPANTALLA=PANTALLA;
 PANTALLA=P_ABOUT;
for(yy=130;yy<350;yy++)
   for(xx=205;xx<435;xx++)
     PPVGA(xx,yy,12);
 for(yy=0;yy<128;yy++)
   for(xx=0;xx<128;xx++)
     if(logo[(yy<<7)+xx]) PPVGA(xx+256,yy+190,logo[(yy<<7)+xx]);
 SetBotones(P_ABOUT);
print("Este programa fue creado por",207,140 ,GRIS,127,1);
print("German Mendez Bravo.",207,150 ,GRIS,127,1);
print("Para la materia 'Programacion I'",207,160 ,GRIS,127,1);
print("como proyecto final.",207,170 ,GRIS,127,1);

print("Instituto Tecnologico de Morelia",207,185 ,GRIS-2,127,1);
print("Todos los derechos reservados.",207,322 ,GRIS-2,127,1);
print("Copyright(C) 1998.",207,332 ,GRIS-2,127,1);
 PutTxt("Acerca de...", 250,boton[B_ABOUT].y+2,VERDE,0,1);

 escribe_en_menu("Ayuda", B_AYUDA);

 MouseOn();
 DoButtons(1);
 while(!NULL) {
   raw_key=0;
   MouseStuff();
   if(mb&1) checa_boton();
   else {
     checa_etiqueta();
     if(boton_pressed) {
       procesa_boton(boton_pressed);
       if(boton_pressed==B_STOP+1) break;
       boton_pressed=0;
       DoButtons(1);
     }
   }
   if(raw_key==MAKE_ESC) break;
   procesa_comando(raw_key);
 }
  if(OLDPANTALLA==P_MAIN) {
    main_head();
  }
  if(OLDPANTALLA==P_OPCIONES) {
    opciones_head();
    PANTALLA=P_OPCIONES;
  }
  if(OLDPANTALLA==P_MUERTO) {
    muerto_head();
    PANTALLA=P_MUERTO;
  }
  if(OLDPANTALLA==P_GANASTE) {
    ganaste_head();
    PANTALLA=P_GANASTE;
  }
  if(OLDPANTALLA==P_PRINCIPAL) {
    raw_key=0;
    SetBotones(P_PRINCIPAL);
    MouseOff();
    EtiquetaOff();
    if(!stop&&!TERMINADO) restaura_cuarto();
    MouseOn();
  }
  raw_key=0;
  boton_pressed=0;
}
void Ayuda(void) {
  char *fondo=(char *)malloc(352u*144);
  int x,y;
  if(!fondo) return;
  EtiquetaOff();
  MouseOff();
  for(y=0;y<144;y++)
    for(x=0;x<352;x++) {
      fondo[y*352u+x]=GPVGA(x+144,y+180);
      PPVGA(x+144,y+180,FONDO_ETIQUETA);
    }
  enmarca(144,180,496,324,1,4,1);
  PutTxt("Como jugar",160,190,VERDE,0,1);
  print("Flechas o clic: caminar.",160,216,BLANCO,127,1);
  print("Clic derecho: parar. Enter: atacar.",160,230,BLANCO,127,1);
  print("Cruza las salidas y encuentra las 4 gemas.",160,244,BLANCO,127,1);
  print("F2: guardar. F3: cargar. M: sonido.",160,258,BLANCO,127,1);
  print("Azul: elixir. Morado: veneno.",160,269,BLANCO,127,1);
  print("Dorado: espada. Verde: vida extra.",160,279,BLANCO,127,1);
  print("Escudo: armadura. Espada: mas dano.",160,287,BLANCO,127,1);
  print("Botas: prisa. Grillete: peso. Velo: sigilo.",160,300,BLANCO,127,1);
  print("Al cambiar equipo, dejas el anterior.",160,312,BLANCO,127,1);
  while(mb) { MouseStat(); Musica(); }
  raw_key=0;
  while(!raw_key&&!mb) { MouseStat(); Musica(); }
  while(mb) { MouseStat(); Musica(); }
  raw_key=0;
  for(y=0;y<144;y++) CopiaVGA(144,y+180,fondo+y*352u,352);
  free(fondo);
  MouseOn();
}
void Guardar(void) {
  save_mapa("MAPA.SAV");
  if(PANTALLA!=P_PRINCIPAL) raw_key=1;
}
void procesa_boton(char boton) {
EtiquetaOff();
iq_etiqueta=0;
  if(boton==B_OPCIONES+1) opciones();
  if(boton==B_TERMINA+1) ToMain();
  if(boton==B_EXIT+1) Termina(0);
  if(boton==B_RESTART+1) Reiniciar("MAPA.DAT"); /* R */
  if(boton==B_START+1) Reiniciar("MAPA.DAT"); /* R */
  if(boton==B_TERMINA+1) ToMain(); /* S */
  if(boton==B_GUARDAR+1) Guardar(); /* G */
  if(boton==B_CARGAR+1) Reiniciar("MAPA.SAV"); /* C */
  if(boton==B_AYUDA+1) Ayuda(); /* A */
  if(boton==B_ABOUT+1) Acerca_de();
}
void procesa_comando(char tecla) {
if(tecla) {
  if(tecla==50) {  /* M */
    silencio=!silencio;
    if(silencio) ApagaAudio();
    raw_key=0;
    return;
  }
  if(PANTALLA==P_PRINCIPAL) {
    if(tecla == 1) opciones();
    if(key_table[INDEX_CTRL] && tecla==24) opciones();   /* CTRL+O */
    if(key_table[INDEX_CTRL] && tecla==34) Guardar();   /* CTRL+G */
    if(key_table[INDEX_CTRL] && tecla==46) Reiniciar("MAPA.SAV"); /* CTRL+C */
    if(key_table[INDEX_CTRL] && tecla == 45) ToMain();  /* CTRL+X */
    if(key_table[INDEX_ALT] && tecla == 48) Acerca_de();  /* ALT+B */
    if(tecla == 59) Ayuda(); /* F1 */
    if(tecla == 60) Guardar(); /* F2 */
    if(tecla == 61) Reiniciar("MAPA.SAV"); /* F3 */
    if(tecla == 28) ataca(); /* ENTER */
    if(tecla == 57) {  /* ESPACIO */
      sinf[0].chase=0;
      cancela_ruta();
      raw_key=0;
    }
  }
  if(PANTALLA==P_MUERTO||PANTALLA==P_GANASTE) {
    if(tecla == 31) Termina(0); /* S */
  }
  if(PANTALLA==P_OPCIONES) {
    if(tecla == 31) ToMain(); /* S */
  }
  if(PANTALLA==P_OPCIONES||PANTALLA==P_ABOUT||PANTALLA==P_MUERTO||PANTALLA==P_MAIN||PANTALLA==P_GANASTE) {
    if(tecla == 30) Ayuda(); /* A */
    if(tecla == 59) Ayuda(); /* F1 */
  }
  if(PANTALLA==P_MAIN) {
    if(tecla == 23 || tecla == 28) Reiniciar("MAPA.DAT"); /* I o Enter */
    if(tecla == 31) Termina(0); /* S */
  }
  if(PANTALLA==P_OPCIONES||PANTALLA==P_MAIN) {
    if(tecla == 46) Reiniciar("MAPA.SAV"); /* C */
    if(key_table[INDEX_ALT] && tecla == 48) Acerca_de();  /* ALT+B */

    if(key_table[INDEX_CTRL] && tecla==46) Reiniciar("MAPA.SAV");   /* CTRL+C */
  }
  if(PANTALLA==P_OPCIONES) {
    if(tecla == 19) Reiniciar("MAPA.DAT"); /* R */
    if(tecla == 34) Guardar(); /* G */
    if(tecla == 31) ToMain(); /* S */
    if(key_table[INDEX_CTRL] && tecla==34) Guardar();   /* CTRL+G */
  }
  if(PANTALLA==P_MUERTO||PANTALLA==P_GANASTE) {
    if(tecla == 19) Reiniciar("MAPA.DAT"); /* R */
    if(tecla == 46) Reiniciar("MAPA.SAV"); /* C */
    if(key_table[INDEX_ALT] && tecla == 48) Acerca_de();  /* ALT+B */

    if(key_table[INDEX_CTRL] && tecla==34) Guardar();   /* CTRL+G */
    if(key_table[INDEX_CTRL] && tecla==46) Reiniciar("MAPA.SAV");   /* CTRL+C */
  }
}
}
void barra(unsigned char tipo, unsigned char energia) {
 int xx,yy;
 int yplus=55;
 int xplus=7;
 char suma;
 char color=190;
 char UNMOUSE=0;
 if(energia>22) color=189;
 if(energia>44) color=188;
 if(energia>66) color=187;
 if(tipo) xplus=20;
 if(((mx+9>=xplus)&&(mx<=xplus+6))&&((my+17>=yplus)&&(my<=yplus+113))) {
   if(MOUSE) UNMOUSE=1;
   MouseOff();
 }

 for(yy=0;yy<113;yy++)
   for(xx=0;xx<6;xx++) {
     if(xx==0) suma=1;
     else suma=0;
     if(yy<113-energia) PPVGA(xx+xplus,yy+yplus,239);
     else PPVGA(xx+xplus,yy+yplus,color+suma);
   }
 if(UNMOUSE) MouseOn();
}
void energia(char personaje, char reset) {
 static char oldenergia=0;
 static char oldenergia_0=0;
if(PANTALLA!=P_MAIN) {
if(!reset) {
 if(!personaje) {
   if(oldenergia_0!=sinf[0].energia) {
     barra(0,sinf[0].energia);
     oldenergia_0=sinf[0].energia;
   }
 }
 else {
   if(oldenergia!=sinf[personaje].energia) {
     barra(1,sinf[personaje].energia);
     oldenergia=sinf[personaje].energia;
   }
 }
}
else {
  if(reset==2) barra(1,0);
  oldenergia_0=0;
  oldenergia=0;
}
}
}
void IO_check(void) {
  static char botones_mouse;
  char pulsado=mb&~botones_mouse,dir=0,enemigo=0,teclado=0;
  int x=mx_celda,y=my_celda;
  tipos &h=sinf[0];
  botones_mouse=mb;
  if(x>19) x=19;
  if(y>14) y=14;
  if(mx==0) { x=1; dir=7; }
  else if(mx>=639) dir=3;
  else if(my==0) dir=1;
  else if(my>=479) dir=5;
  if(!dir) enemigo=Enemigo(x,y);
  cambio=dir?2:enemigo?1:0;
  if(mb&1) {
    if(mx>0&&mx<32) checa_boton();
    else if((pulsado&1)&&EnCuarto(x,y)) {
      cancela_ruta();
      h.chase=enemigo;
      if(!enemigo) { ruta_x=x; ruta_y=y; salida_ruta=dir; }
    }
  }
  if(pulsado&2) {
    cancela_ruta();
    h.chase=0;
    if(!h.proceso&&EnCuarto(x,y)) {
      h.xx_dest=x; h.yy_dest=y;
      cambia_vision(0);
      Destino(0,0);
    }
  }
  if(!mb) {
    checa_etiqueta();
    if(boton_pressed) {
      procesa_boton(boton_pressed);
      boton_pressed=0;
      DoButtons(1);
    }
  }
  procesa_comando(raw_key);
  if(stop||TERMINADO) return;

  x=key_table[INDEX_RIGHT]-key_table[INDEX_LEFT];
  y=key_table[INDEX_DOWN]-key_table[INDEX_UP];
  if(x||y) {
    cancela_ruta();
    h.chase=0;
    if(x&&y) {
      if(eje_horizontal) y=0;
      else x=0;
    }
    if(x) teclado=x>0?3:7;
    else teclado=y>0?5:1;
  }
  if(mb||h.proceso) iq_heroe=0;
  if(!h.proceso) {
    Destino(0,0);
    if(teclado) {
      Destino(0,teclado);
      if(!EnCuarto(h.xx_dest,h.yy_dest)) {
        if(h.xx_dest>19) nueva=3;
        else if(h.xx_dest<1) nueva=7;
        else if(h.yy_dest<0) nueva=1;
        else nueva=5;
        Destino(0,0);
      }
    }
    else if(h.chase) {
      tipos &e=sinf[h.chase];
      if(e.existe!=1||e.cuarto!=cuarto_activo) h.chase=0;
      else if(distancia(h.xx,h.yy,e.xx,e.yy)==1) Combate(0,h.chase);
      else Destino(0,BuscaRuta(0,e.xx,e.yy,RUTA_VECINO,0));
    }
    else if(ruta_x) {
      if(h.xx==ruta_x&&h.yy==ruta_y) {
        if(salida_ruta) nueva=salida_ruta;
        else cancela_ruta();
      }
      else {
        if(ruta_pos&&!PasoLibre(cuarto_activo,h.xx,h.yy,ruta[ruta_pos-1],0))
          ruta_largo=0;
        if(!ruta_largo&&(unsigned int)(iq_hit-p_ruta)>=8) {
          p_ruta=iq_hit;
          ruta_pos=ruta_largo=BuscaRuta(0,ruta_x,ruta_y,RUTA_CELDA,ruta);
          if(!ruta_largo) ruta_pos=ruta_largo=BuscaRuta(0,ruta_x,ruta_y,RUTA_CELDA,ruta,1);
          if(!ruta_largo) cancela_ruta();
        }
        if(ruta_pos&&PasoLibre(cuarto_activo,h.xx,h.yy,ruta[ruta_pos-1],0))
          Destino(0,ruta[ruta_pos-1]);
      }
    }
    else if(iq_heroe>=800) {
      iq_heroe=700;
      h.vision=rand()%8+1;
    }
  }
}
void cuarto_heroe(void) {
  if(nueva) {
    if(Salida(cuarto_activo,sinf[0].xx,sinf[0].yy,nueva,0)!=2) cancela_ruta();
    nueva=0;
  }
}
void main(void) {
/* Aqui inicia el juego:                                                   */
 reserva_memoria();
 abre_archivos();
 Old_Isr_1Ch = getvect(TIME_KEEPER_INT); /* Nos colgamos de la interrupcion*/
 setvect(TIME_KEEPER_INT, Autotime);     /* 1Ch que corresponde al reloj.  */

 Old_Isr_09h = getvect(KEYBOARD_INT); /* Nos apoderamos de la interrupcion */
 setvect(KEYBOARD_INT, New_Key_Int);  /* 09h que corresponde al teclado.   */
 Speed_PC(SPEED);
 InitAudio();
 InitBanks();
 InitButtons();
 FadeOut(9);
 SetVGA();
 MOUSE_ACTIVO=InitMouse();
 MouseSet(10);
FadeOut(0);
load_BMP("inicio.raw",1,v_paleta);
FadeIn(0, v_paleta);
if(MOUSE_ACTIVO) PutTxt("Mouse Instalado",10,10,METAL,0,1);
else PutTxt("Mouse No instalado",10,10,METAL,0,1);

timer(5);
raw_key=0;            /* Espera una */
while((!raw_key)&&(!mb)) {
  MouseStat();
  CapturaPantalla();
  Musica();
}
SetMouse(320, 240);
while(!NULL) {
  FadeOut(0);
  PANTALLA=P_MAIN;
  main_opciones();
  TERMINADO=0;
  while(!TERMINADO) {
    PANTALLA=P_PRINCIPAL;
    for(current=0;current<MAX_GUYS;current++)
      if(sinf[current].cuarto==cuarto_activo) sinf[current].proceso=0;
    render_mapa(cuarto_activo);
    nuevocuarto=cuarto_activo;
    restaura_cuarto();
    SetMouse((sinf[0].xx<<5)+15, (sinf[0].yy<<5)+15);
    MouseOn();
    /* Hacer reset a las variables necesarias:                               */
    current=0;
    cancela_ruta();
    golpea(0,0,1);
    gira_sprites(1);
    mov_sprites(1);
    gemas_completas(1);
    sinf[0].proceso=0;
     /* Inicia ciclo dentro del cuarto:                                      */
     while(!TERMINADO) {
       PANTALLA=P_PRINCIPAL;
       procesos=0;
       current++;
       if(current>MAX_GUYS-1) {
        WaitRetrace();
        MouseStuff();
        current=0;
        /* Cambios de energia */
        show_vidas(sinf_0_vidas,0);
        if(sinf[0].chase) energia(sinf[0].chase,0);
        else energia(sinf[0].chase,2);
        energia(0,0);
       }
       cuarto=sinf[current].cuarto;
       if(sinf[current].existe&&(cuarto==cuarto_activo||cuarto==sinf_0_oldcuarto)) {
         if(current==0) {
           IO_check();
           cuarto_heroe();
         }
         else seguir_heroe(current);
         if(stop||TERMINADO) break;
         if(sinf[current].proceso!=16) {
           ajusta_sprites();
           gira_sprites(0);
           mov_sprites(0);
           kill(current);
           if(current&&sinf[current].chase&&cuarto!=cuarto_activo&&
              !sinf[current].proceso&&sinf[current].xx==sinf_0_oldcuarto_xx&&
              sinf[current].yy==sinf_0_oldcuarto_yy)
             Salida(cuarto,sinf_0_oldcuarto_xx,sinf_0_oldcuarto_yy,ultima_salida,current);
           if(!current) gemas_completas(0);
         }
         else if((unsigned int)(iq_hit-p_hit[current])>10) golpea(current,0,0);
         if(iq==0&&PANTALLA==P_PRINCIPAL) renova_sprites();
       }
     }
  mb=0;
  stop=0;
  EtiquetaOff();
  MouseOff();
  sinf[0].cuarto=nuevocuarto;
  clean_cuarto(cuarto_activo);
  sinf_0_oldcuarto=cuarto_activo;
  cuarto_activo=nuevocuarto;
  }
}
/* Termina el programa */
}
void ToMain(void) {
  TERMINADO=1;
  boton_pressed=B_STOP+1;
  raw_key=1;
}
void Termina(char error) {
 MouseOff();
if(!error) FadeOut(0);
 SetTxt();
 /* devolvemos el control al 1Ch original:                                 */
 setvect(TIME_KEEPER_INT, Old_Isr_1Ch);
 /* devolvemos el control al 09h original:                                 */
 setvect(KEYBOARD_INT, Old_Isr_09h);
 ApagaAudio();
 Speed_PC(0xFFFF);
 if(error) ERROR(error,0);
 exit(0);
}
void carga_mapas(void) {
mensaje("Espere por favor...  Cargando mapas...",242);
/* Acomodando mapas: */
int cuarto, xx, yy,q,q2;
char lugar;
for(cuarto=0;cuarto<NUM_CUARTOS;cuarto++) {
  for(yy=0;yy<15;yy++)
    for(xx=0;xx<19;xx++) {
      q2=Cuarto(cuarto)+6+((((yy<<4)+(yy<<1)+yy)+xx)<<1);
      if(mapa[q2+1]==15) {
	lugar=0;
	if(yy-1>=0) {
	  q=Cuarto(cuarto)+6+((((((yy-1)<<4)+((yy-1)<<1)+(yy-1))+xx)<<1)+1);
	  if((!(mapa[q]&224))&&(mapa[q]&31)) lugar=lugar|8;
	}
	if(xx-1>=0) {
	  q=Cuarto(cuarto)+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1);
	  if((!(mapa[q]&224))&&(mapa[q]&31)) lugar=lugar|4;
	}
	if(yy+1<15) {
	  q=Cuarto(cuarto)+6+((((((yy+1)<<4)+((yy+1)<<1)+(yy+1))+xx)<<1)+1);
	  if((!(mapa[q]&224))&&(mapa[q]&31)) lugar=lugar|2;
	}
	if(xx+1<19) {
	  q=Cuarto(cuarto)+6+(((((yy<<4)+(yy<<1)+yy)+(xx+1))<<1)+1);
	  if((!(mapa[q]&224))&&(mapa[q]&31)) lugar=lugar|1;
	}
	if(lugar) mapa[q2+1]=lugar;
	else mapa[q2+1]=16;
      }
      if(mapa[q2]==15) {
	if(xx-1>=0&&yy-1>=0) {
	  q=Cuarto(cuarto)+6+(((((yy-1)<<4)+((yy-1)<<1)+(yy-1))+(xx-1))<<1); mapa[q] = mapa[q]|1;
	}
	if(yy-1>=0) {
	  q=Cuarto(cuarto)+6+(((((yy-1)<<4)+((yy-1)<<1)+(yy-1))+xx)<<1);     mapa[q] = mapa[q]|3;
	}
	if(xx+1<19&&yy-1>=0) {
	 q=Cuarto(cuarto)+6+(((((yy-1)<<4)+((yy-1)<<1)+(yy-1))+(xx+1))<<1); mapa[q] = mapa[q]|2;
	}

	if(xx-1>=0) {
	  q=Cuarto(cuarto)+6+((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1); mapa[q] = mapa[q]|9;
	}
	if(xx+1<19) {
	  q=Cuarto(cuarto)+6+((((yy<<4)+(yy<<1)+yy)+(xx+1))<<1); mapa[q] = mapa[q]|6;
	}

	if(xx-1>=0&&yy+1<15) {
	  q=Cuarto(cuarto)+6+(((((yy+1)<<4)+((yy+1)<<1)+(yy+1))+(xx-1))<<1); mapa[q] = mapa[q]|8;
	}
	if(yy+1<15) {
	  q=Cuarto(cuarto)+6+(((((yy+1)<<4)+((yy+1)<<1)+(yy+1))+xx)<<1);     mapa[q] = mapa[q]|12;
	}
	if(xx+1<19&&yy+1<15) {
	  q=Cuarto(cuarto)+6+(((((yy+1)<<4)+((yy+1)<<1)+(yy+1))+(xx+1))<<1); mapa[q] = mapa[q]|4;
	}
      }
    }
}
}

/* Guarda las capas fijas aunque los personajes cambien de celda. */
void render_mapa(char cuarto) {
  int x,y,i;
  unsigned char tipo;
  piso=mapa[Cuarto(cuarto)];
  dark=(piso==32);
  for(y=0;y<15;y++)
    for(x=1;x<=19;x++) {
      i=Celda(x,y);
      tipo=Objeto(cuarto,x,y);
      fondo_encima[i]=(tipo&&tipo<=VELO)?tipo+36:0;
      fondo_variante[i]=rand()%4;
    }
  for(i=0;i<5;i++) {
    x=rand()%17+1;
    y=rand()%13;
    if(!Objeto(cuarto,x,y)) fondo_variante[Celda(x,y)]|=4+(rand()%2)*8;
  }
  for(i=0;i<8;i++) fondo_indice[i]=-1;
}
void dibuja_cuarto(void) {
  int x,y;
  for(y=0;y<480;y++) CopiaVGA(0,y,barra_fondo+(y<<5),32);
  for(y=0;y<15;y++)
    for(x=1;x<=19;x++) CopiaCelda(x,y);
  MuestraEquipo();
  energia(0,1);
  show_vidas(0,1);
}
void restaura_cuarto(void) {
  unsigned char anterior=current;
  char sala=cuarto;
  dibuja_cuarto();
  cuarto=cuarto_activo;
  for(current=0;current<MAX_GUYS;current++)
    if(sinf[current].existe&&sinf[current].cuarto==cuarto_activo) repinta_actor();
  current=anterior;
  cuarto=sala;
  gemas_completas(1);
}
void acomoda_personajes(void) {
int xx, yy;
char cuarto;
unsigned char personaje;
   /* Acomodando personajes en el mapa */
 for(xx=0;xx<MAX_GUYS;xx++) {
   sinf[xx].existe=sinf[xx].chase=herido[xx]=0;
   p_hit[xx]=p_piensa[xx]=iq_hit;
 }
 for(cuarto=0;cuarto<NUM_CUARTOS;cuarto++)
   for(yy=0;yy<15;yy++)
     for(xx=1;xx<=19;xx++) {
       personaje=Objeto(cuarto,xx,yy);
       if(personaje<99) continue;
       if(personaje>=99+MAX_GUYS) Termina(4);
       personaje-=99;
       tipos &e=sinf[personaje];
       if(e.tipo<1||e.tipo>5||e.existe) Termina(4);
       e.xx=e.xx_old=e.xx_dest=xx;
       e.yy=e.yy_old=e.yy_dest=yy;
       e.donde=e.vision=(rand()%8)+1;
       e.existe=1;
       e.proceso=0;
       e.cuarto=cuarto;
     }
 if(!sinf[0].existe||sinf[0].cuarto!=cuarto_activo) Termina(4);
}
/* Funcion para limpiar un cuarto */
char Botin(char personaje) {
  const char objetos[2][6]={
    {0,0,ELIXIR,VELO,ESCUDO,VENENO},
    {0,0,ESPADA,ELIXIR,BOTAS,GRILLETE}
  };
  char tipo=sinf[personaje].tipo;
  if(!personaje||tipo<2||tipo>5||(personaje+tipo)%5) return 0;
  return objetos[(personaje/5)&1][tipo];
}
void RetiraPersonaje(char personaje, char visible) {
  tipos &e=sinf[personaje];
  if(Objeto(e.cuarto,e.xx,e.yy)==personaje+99) {
    char objeto=Botin(personaje);
    Objeto(e.cuarto,e.xx,e.yy)=objeto;
    if(visible) RefrescaObjeto(e.xx,e.yy,objeto);
  }
  e.existe=e.proceso=e.chase=e.energia=0;
}
void clean_cuarto(char cuarto) {
  int x,y;
  unsigned char personaje;
  for(personaje=1;personaje<MAX_GUYS;personaje++)
    if(sinf[personaje].cuarto==cuarto&&sinf[personaje].existe==2)
      RetiraPersonaje(personaje,0);
  for(y=0;y<15;y++)
    for(x=1;x<=19;x++)
      if((unsigned char)Objeto(cuarto,x,y)>=99) Objeto(cuarto,x,y)=0;
  for(personaje=0;personaje<MAX_GUYS;personaje++) {
    tipos &e=sinf[personaje];
    if(e.cuarto!=cuarto) continue;
    if(e.existe==1) {
      Objeto(cuarto,e.xx,e.yy)=personaje+99;
      e.xx_dest=e.xx_old=e.xx;
      e.yy_dest=e.yy_old=e.yy;
      e.proceso=0;
    }
  }
}

/* Funcion que sirve para reservar memoria para los sprites                */
/* Aqui se aloja la memoria necesaria para todo                            */
void reserva_memoria(void) {
 if(!(barra_fondo=(char *)malloc(32*480))) ERROR(1,1);
 if(!(fondo_cache=(char *)malloc(8*1024))) ERROR(1,2);

 /* Reservando memoria para los sprites:                                      */
 /* los sprites son de 32x32 bytes, en cuatro posiciones y cinco direcciones
    cada uno 32x32x4x5, esto mas un sprite extra mas para futuras expansiones */
 if(!(sprite1 = (char far *)farmalloc(21504)))ERROR(1,3);
 if(!(sprite2 = (char far *)farmalloc(21504)))ERROR(1,4);
 if(!(sprite3 = (char far *)farmalloc(21504)))ERROR(1,5);
 if(!(sprite6 = (char far *)farmalloc(4096)))ERROR(1,8);

 /* Reservando memoria para los datos del mapa:                               */
 if(!(mapa = (char *)malloc(NUM_CUARTOS*TAM_CUARTO)))ERROR(1,9);


 /* Reservando memoria para los sprites no moviles:                           */
 if(!(land = (char *)malloc(13312)))ERROR(1,11); /* Pasto y tierra            */
 if(!(rock = (char *)malloc(17408)))ERROR(1,12); /* Paredes y piedras         */
 if(!(tree = (char *)malloc(3072)))ERROR(1,13);  /* Tres Arboles diferentes   */
 if(!(tile = (char *)malloc(1024)))ERROR(1,14);  /* Fondo de los menues       */

 if(!(v_mouse = (char *)malloc(4096)))ERROR(1,15);  /* Buffer del moiuse      */
 if(!(botones = (char *)malloc(684)))ERROR(1,16);   /* Botones en estado
						       presionado y suelto    */

 if(!(logo = (char *)malloc(16384)))ERROR(1,17);    /* Logo del ITM (128x128) */

}
/* Abre los mismos pasos en las partidas guardadas antes del cambio. */
void abre_pasajes(void) {
  const char pasos[][4]={
     {1,4,9,2}, {2,16,8,33}, {7,14,4,32}, {13,13,4,33},
     {18,4,5,8}, {22,2,13,33}, {22,5,10,32}, {23,12,12,33}
  };
  int i;
  for(i=0;i<sizeof(pasos)/sizeof(pasos[0]);i++) {
    char &objeto=Objeto(pasos[i][0],pasos[i][1],pasos[i][2]);
    if(objeto==pasos[i][3]) objeto=0;
  }
}
/* El bit alto del encabezado indica que ya se sembraron los objetos. */
void siembra_objetos(void) {
  const char objetos[][4]={
    {1,6,10,AMULETO}, {6,6,2,ELIXIR}, {6,16,2,CORAZON},
    {7,5,8,ELIXIR}, {7,12,4,VENENO}, {8,13,5,VENENO},
    {11,8,3,ELIXIR}, {12,9,10,ELIXIR}, {13,9,11,AMULETO},
    {14,16,8,VENENO}, {16,11,8,ELIXIR}, {18,11,12,CORAZON},
    {19,8,8,ELIXIR}, {19,17,10,VENENO}, {22,8,7,ELIXIR},
    {23,13,10,VENENO}, {24,7,4,CORAZON},
    {11,14,8,ESCUDO}, {12,14,10,ESCUDO}, {16,7,3,ESCUDO}, {22,16,4,ESCUDO},
    {6,14,2,ESPADA}, {7,7,7,BOTAS}, {8,5,12,GRILLETE},
    {9,9,7,VELO}, {11,15,10,VELO}, {12,5,4,BOTAS},
    {13,12,9,GRILLETE}, {14,6,2,ESPADA}, {16,13,6,VELO},
    {18,13,4,GRILLETE}, {23,15,8,BOTAS}
  };
  char falta=~mapa[5], objeto, marca;
  int i;
  if(mapa[5]&MAPA_ESCUDO_ANTIGUO) {
    if(!Equipo()) Equipa(ESCUDO);
    mapa[5]&=~MAPA_ESCUDO_ANTIGUO;
  }
  if(!(falta&(MAPA_SIEMBRA_OBJETOS|MAPA_SIEMBRA_ESCUDOS|MAPA_SIEMBRA_EQUIPO))) return;
  for(i=0;i<sizeof(objetos)/sizeof(objetos[0]);i++) {
    char &celda=Objeto(objetos[i][0],objetos[i][1],objetos[i][2]);
    objeto=objetos[i][3];
    if(objeto>ESCUDO) marca=MAPA_SIEMBRA_EQUIPO;
    else marca=objeto==ESCUDO?MAPA_SIEMBRA_ESCUDOS:MAPA_SIEMBRA_OBJETOS;
    if((falta&marca)&&!celda) celda=objeto;
  }
  mapa[5]|=MAPA_SIEMBRA_OBJETOS|MAPA_SIEMBRA_ESCUDOS|MAPA_SIEMBRA_EQUIPO;
}
/* Funcion para abrir un juego deseado */
void abre_mapa(char *filename) {
FILE *archivo;
if ((archivo = fopen(filename, "rb")) == NULL) {
   SetTxt();
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado el archivo de mapas\n");
   Termina(0);
}
if(fread(mapa,Cuarto(NUM_CUARTOS),1,archivo)!=1||
   fread(&cuarto_activo,sizeof(cuarto_activo),1,archivo)!=1||
   fread(sinf,sizeof(tipos)*MAX_GUYS,1,archivo)!=1||
   fread(&sinf_0_vidas,sizeof(sinf_0_vidas),1,archivo)!=1||
   fread(&sinf_0_powr,sizeof(sinf_0_powr),1,archivo)!=1||
   fread(gemas,sizeof(gemas),1,archivo)!=1||
   cuarto_activo>=NUM_CUARTOS) Termina(4);
abre_pasajes();
siembra_objetos();
nuevocuarto=sinf_0_oldcuarto=cuarto_activo;
ultima_salida=0;
fclose(archivo);
}
/* Funcion para guardar el juego */
void save_mapa(char *filename) {
  FILE *archivo=fopen("FLAB.$$$","wb");
  int sala,i,p,error;
  char datos[TAM_CUARTO], anterior;
  if(!archivo) return;
  for(sala=0;sala<NUM_CUARTOS;sala++) {
    memcpy(datos,mapa+Cuarto(sala),sizeof(datos));
    for(i=7;i<TAM_CUARTO;i+=2)
      if((unsigned char)datos[i]>=99) datos[i]=0;
    for(p=0;p<MAX_GUYS;p++) {
      tipos &e=sinf[p];
      if(e.cuarto!=sala||!e.existe) continue;
      i=7+2*Celda(e.xx,e.yy);
      if(e.existe==1) datos[i]=p+99;
      else if(Objeto(sala,e.xx,e.yy)==p+99) datos[i]=Botin(p);
    }
    fwrite(datos,1,sizeof(datos),archivo);
  }
  fwrite(&cuarto_activo,sizeof(cuarto_activo),1,archivo);
  fwrite(sinf,sizeof(tipos)*MAX_GUYS,1,archivo);
  fwrite(&sinf_0_vidas,sizeof(sinf_0_vidas),1,archivo);
  fwrite(&sinf_0_powr,sizeof(sinf_0_powr),1,archivo);
  fwrite(gemas,sizeof(gemas),1,archivo);
  error=ferror(archivo);
  if(fclose(archivo)||error) {
    remove("FLAB.$$$");
    return;
  }
  archivo=fopen(filename,"rb");
  anterior=(archivo!=0);
  if(anterior) {
    fclose(archivo);
    if(rename(filename,"FLAB.BAK")) {
      remove("FLAB.$$$");
      return;
    }
  }
  if(rename("FLAB.$$$",filename)) {
    if(anterior) rename("FLAB.BAK",filename);
    remove("FLAB.$$$");
  }
  else if(anterior) remove("FLAB.BAK");
}
void Reiniciar(char *filename) {
/* Iniciando personajes, mapa y juego */
if(PANTALLA==P_PRINCIPAL) energia(0,2);
show_vidas(0,1);
abre_mapa(filename);
carga_mapas();
acomoda_personajes();
stop=1;
if(PANTALLA!=P_PRINCIPAL) {
 boton_pressed=B_STOP+1;
 raw_key=1;
}
}
void gemas_completas(char reset) {
static char gemas_puestas[4];
char gema;
char cuenta=0;
  if(!reset) {
    for(gema=0;gema<4;gema++) {
     if(gemas[gema]){
       cuenta++;
       if(!gemas_puestas[gema]) {
         gemas_puestas[gema]=1;
         PutSprite(gema+116,0,10+gema,1,32);
       }
     }
    }
  }
  else
    for(gema=0;gema<4;gema++) gemas_puestas[gema]=0;
if(cuenta==4) ganaste();
}
/* Para matar a un personaje hay que borrarlo del mapa y desactivarlo  */
void kill(char personaje) {
  tipos &e=sinf[personaje];
  if(e.existe==2&&!(e.proceso&1)) RetiraPersonaje(personaje,e.cuarto==cuarto_activo);
}

/* Funcion que sirve para leer de los archivos del juego, los datos necesarios*/
void LeeRecurso(char *nombre, char *destino, unsigned int bytes) {
  FILE *archivo=fopen(nombre,"rb");
  if(!archivo||fread(destino,1,bytes,archivo)!=bytes) {
    fprintf(stderr,"\nERROR: Revisa %s\n",nombre);
    exit(2);
  }
  fclose(archivo);
}
/* Una hoja alterna propia reemplaza la variante del personaje. */
char *LeeAlterno(char *nombre, char *base) {
  FILE *archivo=fopen(nombre,"rb");
  char fila[32], *hoja=0;
  int i,j;
  if(!archivo) return 0;
  for(i=0;i<21504;i+=32) {
    if(fread(fila,1,32,archivo)!=32) break;
    if(i<1024) continue;
    for(j=0;j<32;j++)
      if(fila[j]!=base[i+j]) break;
    if(j<32) {
      hoja=(char *)malloc(21504);
      if(!hoja) ERROR(1,18);
      fclose(archivo);
      LeeRecurso(nombre,hoja,21504);
      return hoja;
    }
  }
  fclose(archivo);
  return 0;
}
void abre_archivos(void) {
  int i;
  LeeRecurso("S1.RAW",sprite1,21440);
  for(i=21440;i<21504;i++) sprite1[i]=0;
  LeeRecurso("S2.RAW",sprite2,21504);
  LeeRecurso("S3.RAW",sprite3,21504);
  sprite_alterno[0]=LeeAlterno("S4.RAW",sprite2);
  sprite_alterno[1]=LeeAlterno("S5.RAW",sprite3);
  LeeRecurso("S6.RAW",sprite6,4096);
  LeeRecurso("FONT.CHS",font[0],4096);
  LeeRecurso("BOTONES.RAW",botones,684);
  LeeRecurso("LAND.RAW",land,13312);
  LeeRecurso("ROCK.RAW",rock,17408);
  LeeRecurso("TREE.RAW",tree,3072);
  LeeRecurso("CURSOR.RAW",v_mouse,3072);
  LeeRecurso("LOGO.RAW",logo,16384);
  LeeRecurso("TILE.RAW",tile,1024);
}

void escribe(char *filename, int xx, int yy, char color) {
 FILE *arch;
 char texto[64];
 char s=0;
 int cont=0;
 int cont_lin=0;
 arch = fopen(filename, "rb");
   while(s!='þ'||cont_lin>25) {
     fread(&s, 1, 1, arch);
     if(s==0 || s==13 || cont>56) {
       texto[cont]=0;
       timer(5);
       WaitRetrace();
       PutTxt(texto, xx,yy+(cont_lin*18),color,0,1);
       cont_lin++;
       cont=0;
     }
     else {
       texto[cont]=s;
       cont++;
     }
   }
 fclose(arch);
}
