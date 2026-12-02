#include <stdlib.h>
#include <stdio.h>
#include <dos.h>
#include <mem.h>
#include <alloc.h>
#define INICIA_JUEGO 0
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
#define MEM_NEEDED 525           /* Memoria que el programa necesita para  */
#define REAL_MEM_NEEDED 493776l  /* Ejecutarse.                            */
#define SPEED 0x4DAE          /* Velocidad del programa:                   */
			      /* El chip de reloj en la computadora es     */
			      /* de una velocidad de: 1.19318Mhz =>        */
			      /* 1.19318Mhz / SPEED = ciclos por segundo   */
			      /* o 119318Hz / SPEED = coclos por segundo   */
#define MAX_GUYS 100          /* No. Maximo de sprites totales <155        */
#define NUM_CUARTOS 25        /* Ahora son 25 cuartos      del 0 al 24     */
#define CUARTO_INICIAL 12     /* Ahora es el cuarto 12     del 0 al 24     */
#define HEROE_X_INICIAL 10    /* Lugar inicial del jugador principal en X  */
#define HEROE_Y_INICIAL 7     /* Lugar inicial del jugador principal en Y  */
#define VIDAS 3               /* Numero de vidas que tiene el heroe        */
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
int far *banks;               /* Tabla para localizar si es necesario o no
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
char gemas[4];
char sinf_0_vidas;
char sinf_0_powr;
char sinf_0_oldcuarto;
signed int sinf_0_oldcuarto_xx;
signed int sinf_0_oldcuarto_yy;
char nueva;                   /* Utilizada para saber si cambiar cuarto    */
unsigned char current=0;      /* Indica que personaje se esta procesando   */
char cambio, oldcambio;       /* Tipo de cursor de mouse, y                */
int cursor, oldcursor;        /* posicion donde se encuentra el cursor     */
char procesos, stop;          /* Variables para detener todo               */
char dark;                    /* Grado de oscuridad en el cuarto           */
int curbank, oldbank;         /* Variables que indican bancos              */
unsigned long iq, iq_heroe, iq_etiqueta, iq_hit; /* Cuenta ticks del reloj */
unsigned long p_hit[MAX_GUYS];/* Cuando golpeo un personaje                */
int mx,my,mb;                 /* Indican la posicion actual y la antigua   */
int mxk=0,myk=0,mbk;          /* posicion del mouse y sus botones          */
int mx_celda,my_celda;        /* Posicion del mouse en celdas de 32x32     */
int raw_key;                  /* Estado del teclado                        */
 /* Tabla de estado de las flechas, CTRL, ALT y TAB                        */
int key_table[7] = {0,0,0,0,0,0,0};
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
 char far *sprite4;
 char far *sprite5;
 char far *sprite6;
 char *mapa;
 char *botones;
 char *land;
 char *rock;
 char *tree;
 char *tile;
 char *v_mouse;
 char *logo;

char far *v_buffer1;
char far *v_buffer2;          /* Buffer para la pantalla virtual dividido  */
char far *v_buffer3;          /* en cinco segmentos (bancos)               */
char far *v_buffer4;
char far *v_buffer5;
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
  for(int tmp = 0; tmp<480;tmp++){
    banks[tmp*2] = (unsigned int)((((unsigned long)tmp<<9)+((unsigned long)tmp<<7)) / 65535l);
    banks[tmp*2+1] = (unsigned int)((((unsigned long)tmp<<9)+((unsigned long)tmp<<7)) - ((unsigned long)(banks[tmp*2]) * 65536l));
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
  if ((inicio>256) | (inicio<0) | ((inicio+numero)>256)) return;
  for (i=inicio;i<=(inicio+numero);i++) {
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
  for (i=inicio;i<=(inicio+numero);i++) {
    asm cli;
    outportb(DACWRITE,i);
    outportb(DACDATA,paleta[i][0]);
    outportb(DACDATA,paleta[i][1]);
    outportb(DACDATA,paleta[i][2]);
    asm sti;
  }
}
/* Funcion para mover una zona de la memoria en el buffer a VGA            */
void BufToVGA(int x, int y) {
  unsigned char far *video = (unsigned char far *) 0xA0000000l;
  unsigned int offs;
  unsigned int bank = banks[y<<1];
  unsigned int offi = banks[(y<<1)+1];
if(x < 0||x > 639) goto skip;
if(y < 0||y > 479) goto skip;
  asm {
    mov dx, bank
    mov bx, offi
    add bx, x
    adc dx, 0
    mov offs, bx
    mov bank, dx
  }
  if(bank!=curbank) ToBank(bank);
  if(bank==0) *(video+offs) = *(v_buffer1+offs);
  else if(bank==1) *(video+offs) = *(v_buffer2+offs);
       else if(bank==2) *(video+offs) = *(v_buffer3+offs);
	    else if(bank==3) *(video+offs) = *(v_buffer4+offs);
		 else *(video+offs) = *(v_buffer5+offs); /**/

skip:
}
/* Funcion para mover la memoria en el buffer a VGA                        */
void SplitToVGA(void) {
char far *video = (char far *)0xA0000000l;
char far *videof = (char far *)0xA000ffffl;
WaitRetrace();
asm {
  cli
  mov ax, 0x4F05
  mov bx, 0x0000
  mov dx, 0
  mov curbank, dx
  sti
  int 0x10
}
_fmemcpy(video, v_buffer1,65535u);
*videof = *(v_buffer1+0xffff);
asm {
  cli
  mov ax, 0x4F05
  mov bx, 0x0000
  mov dx, 1
  mov curbank, dx
  int 0x10
  sti
}
_fmemcpy(video, v_buffer2,65535u);
*videof = *(v_buffer2+0xffff);
asm {
  cli
  mov ax, 0x4F05
  mov bx, 0x0000
  mov dx, 2
  mov curbank, dx
  int 0x10
  sti
}
_fmemcpy(video, v_buffer3,65535u);
*videof = *(v_buffer3+0xffff);
asm {
  cli
  mov ax, 0x4F05
  mov bx, 0x0000
  mov dx, 3
  mov curbank, dx
  int 0x10
  sti
}
_fmemcpy(video, v_buffer4,65535u);
*videof = *(v_buffer4+0xffff);
asm {
  cli
  mov ax, 0x4F05
  mov bx, 0x0000
  mov dx, 4
  mov curbank, dx
  int 0x10
  sti
}
_fmemcpy(video, v_buffer5,65535u);
*videof = *(v_buffer5+0xffff);
energia(0,1);
show_vidas(0,1);
}
/* Funcion para escribir un pixel directo a memoria de video */
void PPVGA (int x, int y, char color) {
unsigned int offs;
unsigned int bank = banks[y<<1];
unsigned int offi = banks[(y<<1)+1];
if(x < 0||x > 639) goto skip;
if(y < 0||y > 479) goto skip;
asm {
	mov dx, bank
	mov bx, offi
	add bx, x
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
asm     {
	push 0xA000
	pop es
	mov di, offs
	mov al, color
	stosb
	sti
	}
skip:
}
/* Funcion para escribir un pixel al buffer de video                       */
int PutPixel(int x, int y, char color, char donde) {
  if(donde) {
    PPVGA(x,y,color);
    return(1);
  }
  unsigned int offs;
  unsigned int bank = banks[y<<1];
  unsigned int offi = banks[(y<<1)+1];
if(x < 0||x > 639) goto skip;
if(y < 0||y > 479) goto skip;

  asm {
    mov dx, bank
    mov bx, offi
    add bx, x
    adc dx, 0
    mov offs, bx
    mov bank, dx
  }
  if(bank==0) *(v_buffer1+offs) = color;
  else if(bank==1) *(v_buffer2+offs) = color;
       else if(bank==2) *(v_buffer3+offs) = color;
	    else if(bank==3) *(v_buffer4+offs) = color;
		 else *(v_buffer5+offs) = color;
skip:
return(0);
}

char GPVGA (int x, int y) {
unsigned int offs;
unsigned int bank = banks[y<<1];
unsigned int offi = banks[(y<<1)+1];
char color;
if(x < 0||x > 639) goto skip;
if(y < 0||y > 479) goto skip;
asm {
	mov dx, bank
	mov bx, offi
	add bx, x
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
asm     {
	push 0xA000
	pop es
	mov di, offs
	mov al, [es:di]
	mov color, al
	sti
	}
skip:
return(color);
}
/* Funcion devolver el valor de un pixel en memoria de buffer */
char GetPixel(int x, int y, char donde) {
  if(donde) return(GPVGA(x,y));
  char color;
  unsigned int offs;
  unsigned int bank = banks[y<<1];
  unsigned int offi = banks[(y<<1)+1];
  asm {
    mov dx, bank
    mov bx, offi
    add bx, x
    adc dx, 0
    mov offs, bx
    mov bank, dx
  }
  if(bank==0) color = *(v_buffer1+offs);
  else if(bank==1) color  = *(v_buffer2+offs);
       else if(bank==2) color  = *(v_buffer3+offs);
	    else if(bank==3) color = *(v_buffer4+offs);
		 else color = *(v_buffer5+offs); /**/
return color;
}

/* Funcion que hace cambios de pantalla deslizandola */
void splitslide(void) {
int x,y;
   WaitRetrace();
   for(y=0;y<480;y+=2)
     for(x=32;x<640;x++)  PPVGA(x,y,GetPixel(x,y,0));
   WaitRetrace();
   for(y=479;y>1;y-=2)
     for(x=33;x<640;x++)  PPVGA(x,y,GetPixel(x,y,0));
}
/* Funcion para escribir texto en la pantalla utilizando el texto de BIOS  */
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
  /* El valor del reloj esta en: 0000:046Ch                                */
  unsigned char far *reloj = (unsigned char far *)0x0000046C;
  unsigned int ahora;
  /* Obtener el reloj actual                                               */
  ahora = *reloj;
  /* Esperar hasta que el tiempo halla pasado el tiempo actual mas        */
  /* el tiempo deseado de espera. Cada tick es aproximadamente 55 miliseg.*/
  /* mientras no se acelere el reloj de la maquina.                       */
  while(abs(*reloj - ahora) < ticks);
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
void MouseStuff(void) {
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
unsigned char far *video = (unsigned char far *) 0xA0000000l;
char UNMOUSE=0;
char UNETIQUETA=0;
if(ETIQUETA) {
  EtiquetaOff();
  UNETIQUETA=1;
}
if(MOUSE) {
  MouseOff();
  UNMOUSE=1;
}
archivo = fopen(nombre, "w+b");
ToBank(0);
fwrite(video, 65535u, 1, archivo);
fwrite(video+65535u, 1, 1, archivo);
ToBank(1);
fwrite(video, 65535u, 1, archivo);
fwrite(video+65535u, 1, 1, archivo);
ToBank(2);
fwrite(video, 65535u, 1, archivo);
fwrite(video+65535u, 1, 1, archivo);
ToBank(3);
fwrite(video, 65535u, 1, archivo);
fwrite(video+65535u, 1, 1, archivo);
ToBank(4);
fwrite(video, 45056u, 1, archivo);
fclose(archivo);
if(UNMOUSE) MouseOn();
if(UNETIQUETA) EtiquetaOn(mx,my-10);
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
    sti                    /* Re-activa las interrupciones                 */
    in al, KEY_BUFFER      /* Obtiene la tecla que se presiono             */
    xor ah, ah             /* Poner en cero el byte alto de ax             */
    mov raw_key, ax        /* Guarda la tecla en una variable global       */
    in al, KEY_CONTROL     /* Obtiene el registro de control               */
    or al, 0x82            /* Modifica el registro de control y            */
    out KEY_CONTROL, al    /* escribe el nuevo valor en el mismo puerto    */
    and al, 0x7F           /* Modifica de nuevo el registro de control,    */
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
		       ToGray();
		       save_BMP("SCREEN.RAW");
		       FadeIn(0,v_paleta);
		     }
		     raw_key=0;  /* se libera la tecla */
		     break;

    case MAKE_UP:    /* Se presiona hacia arriba */
		     key_table[INDEX_UP] = 1;
		     break;
    case MAKE_DOWN:  /* Se presiona hacia abajo */
		     key_table[INDEX_DOWN] = 1;
		     break;
    case MAKE_RIGHT: /* Se presiona derecha     */
		     key_table[INDEX_RIGHT] = 1;
		     break;
    case MAKE_LEFT:  /* Se presiona izquierda   */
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
int PutSprite(unsigned char tipo, int xx, int yy,char donde, char celda) {
int x,y,q;
int offs;
char UNMOUSE=0;
char UNETIQUETA=0;
if(tipo==0) return(1);
if(celda==32) {
 xx<<=5;
 yy<<=5;
}
else if(celda==16) {
      xx<<=4;
      yy<<=4;
     }
     else {
      xx*=celda;
      yy*=celda;
     }
q=rand()%2;
  if(((mx+160>=xx)&&(mx<=xx+32))&&(((my-10)+8>=yy)&&((my-10)<=yy+32))) {
    if(ETIQUETA) UNETIQUETA=1;
    EtiquetaOff();
  }
  if(((mx+9>=xx)&&(mx<=xx+32))&&((my+17>=yy)&&(my<=yy+32))) {
   if(MOUSE) UNMOUSE=1;
   MouseOff();
  }
  if(tipo == 31) for(x=0;x<32;x++) for(y=0;y<32;y++)
    PutPixel(xx+x,yy+y,land[(y<<5)+x],donde);
  if(tipo == 32) for(x=0;x<32;x++) for(y=0;y<32;y++)
    PutPixel(xx+x,yy+y,land[(y<<5)+x]-2,donde);
for(x=0;x<32;x++)
 for(y=0;y<32;y++) {
  offs=(y<<5)+x;
  if(tipo == 1 && land[offs+1024]) PutPixel(xx+x,yy+y,land[offs+1024]-dark,donde);
  if(tipo == 2 && land[offs+2048]) PutPixel(xx+x,yy+y,land[offs+2048]-dark,donde);
  if(tipo == 3) {
   if(q){if(land[offs+3072]) PutPixel(xx+x,yy+y,land[offs+3072]-dark,donde);}
   else if(land[((31-y)<<5)+x+11264]) PutPixel(xx+x,yy+y,land[((31-y)<<5)+x+11264]-dark,donde);
  }
  if(tipo==12) {
   if(q){if(land[offs+11264]) PutPixel(xx+x,yy+y,land[offs+11264]-dark,donde);}
   else if(land[((31-y)<<5)+x+3072]) PutPixel(xx+x,yy+y,land[((31-y)<<5)+x+3072]-dark,donde);
  }
  if(tipo == 4 && land[offs+4096]) PutPixel(xx+x,yy+y,land[offs+4096]-dark,donde);
  if(tipo == 5 && land[offs+5120]) PutPixel(xx+x,yy+y,land[offs+5120]-dark,donde);
  if(tipo == 6) {
   if(q){if(land[offs+6144]) PutPixel(xx+x,yy+y,land[offs+6144]-dark,donde);}
   else if(land[(y<<5)+(31-x)+9216]) PutPixel(xx+x,yy+y,land[(y<<5)+(31-x)+9216]-dark,donde);
  }
  if(tipo==9) {
   if(q){if(land[offs+9216]) PutPixel(xx+x,yy+y,land[offs+9216]-dark,donde);}
   else if(land[(y<<5)+(31-x)+6144]) PutPixel(xx+x,yy+y,land[(y<<5)+(31-x)+6144]-dark,donde);
  }
  if(tipo == 7) {
   if(q){if(land[offs+7168]) PutPixel(xx+x,yy+y,land[offs+7168]-dark,donde);}
   else if(land[(y<<5)+(31-x)+10240]) PutPixel(xx+x,yy+y,land[(y<<5)+(31-x)+10240]-dark,donde);
  }
  if(tipo == 11) {
   if(q){if(land[offs+10240]) PutPixel(xx+x,yy+y,land[offs+10240]-dark,donde);}
   else if(land[(y<<5)+(31-x)+7168]) PutPixel(xx+x,yy+y,land[(y<<5)+(31-x)+7168]-dark,donde);
  }
  if(tipo == 8 && land[offs+8192]) PutPixel(xx+x,yy+y,land[offs+8192]-dark,donde);
  if(tipo == 10 && land[(y<<5)+(31-x)+5120]) PutPixel(xx+x,yy+y,land[(y<<5)+(31-x)+5120]-dark,donde);

  if(tipo == 13) {
   if(q) {if(land[((31-y)<<5)+x+10240]) PutPixel(xx+x,yy+y,land[((31-y)<<5)+x+10240]-dark,donde);}
   else if(land[((31-y)<<5)+(31-x)+7168]) PutPixel(xx+x,yy+y,land[((31-y)<<5)+(31-x)+7168]-dark,donde);
  }
  if(tipo == 14) {
   if(q) {if(land[((31-y)<<5)+x+7168]) PutPixel(xx+x, yy+y, land[((31-y)<<5)+x+7168]-dark, donde);}
   else if(land[((31-y)<<5)+(31-x)+10240]) PutPixel(xx+x,yy+y,land[((31-y)<<5)+(31-x)+10240]-dark,donde);
  }
  if(tipo == 15 && land[offs+12288]) PutPixel(xx+x,yy+y,land[offs+12288]-dark,donde);

  if(tipo == 68) {
  if(q) {if(tree[((31-y)<<5)+x+2048]) PutPixel(xx+x,yy+y,tree[((31-y)<<5)+x+2048],donde);}
  else if(tree[((31-y)<<5)+(31-x)+2048]) PutPixel(xx+x,yy+y,tree[((31-y)<<5)+(31-x)+2048],donde);
  }
  if(tipo == 69 && tree[offs]) PutPixel(xx+x,yy+y,tree[offs],donde);
  if(tipo == 70 && tree[offs+1024]) PutPixel(xx+x,yy+y,tree[offs+1024],donde);
  if(tipo == 71) {
   if(q) {if(rock[(y<<5)+x+16384]) PutPixel(xx+x,yy+y,rock[(y<<5)+x+16384],donde);}
   else if(rock[(y<<5)+(31-x)+16384]) PutPixel(xx+x,yy+y,rock[(y<<5)+(31-x)+16384],donde);
  }
  if(tipo == 72 && tile[offs]) PutPixel(xx+x,yy+y,tile[offs],donde);

  if(tipo == 52 && rock[offs]) PutPixel(xx+x,yy+y,rock[offs]-dark,donde);
  if(tipo == 37 && rock[offs+1024]) PutPixel(xx+x,yy+y,rock[offs+1024]-dark,donde);
  if(tipo == 38 && rock[offs+2048]) PutPixel(xx+x,yy+y,rock[offs+2048]-dark,donde);
  if(tipo == 39 && rock[offs+3072]) PutPixel(xx+x,yy+y,rock[offs+3072]-dark,donde);
  if(tipo == 40 && rock[offs+4096]) PutPixel(xx+x,yy+y,rock[offs+4096]-dark,donde);
  if(tipo == 41 && rock[offs+5120]) PutPixel(xx+x,yy+y,rock[offs+5120]-dark,donde);
  if(tipo == 42 && rock[offs+6144]) PutPixel(xx+x,yy+y,rock[offs+6144]-dark,donde);
  if(tipo == 43 && rock[offs+7168]) PutPixel(xx+x,yy+y,rock[offs+7168]-dark,donde);
  if(tipo == 44 && rock[offs+8192]) PutPixel(xx+x,yy+y,rock[offs+8192]-dark,donde);
  if(tipo == 45 && rock[offs+9216]) PutPixel(xx+x,yy+y,rock[offs+9216]-dark,donde);
  if(tipo == 46 && rock[offs+10240]) PutPixel(xx+x,yy+y,rock[offs+10240]-dark,donde);
  if(tipo == 47 && rock[offs+11264]) PutPixel(xx+x,yy+y,rock[offs+11264]-dark,donde);
  if(tipo == 48 && rock[offs+12288]) PutPixel(xx+x,yy+y,rock[offs+12288]-dark,donde);
  if(tipo == 49 && rock[offs+13312]) PutPixel(xx+x,yy+y,rock[offs+13312]-dark,donde);
  if(tipo == 50 && rock[offs+14336]) PutPixel(xx+x,yy+y,rock[offs+14336]-dark,donde);
  if(tipo == 51 && rock[offs+15360]) PutPixel(xx+x,yy+y,rock[offs+15360]-dark,donde);
  /* Gemas magicas : */
  if(tipo == 116 && sprite6[offs]) PutPixel(xx+x,yy+y,sprite6[offs],donde);
  if(tipo == 117 && sprite6[offs+1024]) PutPixel(xx+x,yy+y,sprite6[offs+1024],donde);
  if(tipo == 118 && sprite6[offs+2048]) PutPixel(xx+x,yy+y,sprite6[offs+2048],donde);
  if(tipo == 119 && sprite6[offs+3072]) PutPixel(xx+x,yy+y,sprite6[offs+3072],donde);

  if(tipo == 75 && donde) PPVGA(xx+x,yy+y,GetPixel(xx+x,yy+y,0));
  if(tipo == 76 && donde) {
   if(!mapa[((cuarto<<9)+(cuarto<<6))+6+((((((yy>>5)<<4)+((yy>>5)<<1)+(yy>>5))+((xx>>5)-1))<<1)+1)])
    PPVGA(xx+x,yy+y,GetPixel(xx+x,yy+y,0));
   else
    PPVGA(xx+x,yy+y,mapa[((cuarto<<9)+(cuarto<<6))+6+((((((yy>>5)<<4)+((yy>>5)<<1)+(yy>>5))+((xx>>5)-1))<<1)+1)]);
  }
 }
 if(UNMOUSE) MouseOn();
 if(UNETIQUETA) EtiquetaOn(mx,my+10);
 return(0);
}
/* Para dibujar un sprite movil en (xx,yy) que habitaba en (x_old,y_old) */
/* Este tipo de sprites se escriben directo a memoria                    */
int movil(int x_old, int y_old, int xx, int yy,
	  char far *tipo, char far *oldtipo, char split, char oldsplit, char paleta) {
int x,y,nx,ny;
char UNMOUSE=0;
char UNETIQUETA=0;
char mask[1024];
  if((((mx+160>=xx)&&(mx<=xx+32))&&(((my-10)+8>=yy)&&((my-10)<=yy+32)))||
     (((mx+160>=x_old)&&(mx<=x_old+32))&&(((my-10)+8>=y_old)&&((my-10)<=y_old+32)))) {
    if(ETIQUETA) UNETIQUETA=1;
    EtiquetaOff();
  }
  if((((mx+9>=xx)&&(mx<=xx+32))&&((my+17>=yy)&&(my<=yy+32))) ||
    (((mx+9>=x_old)&&(mx<=x_old+32))&&((my+17>=y_old)&&(my<=y_old+32)))) {
   if(MOUSE) UNMOUSE=1;
   MouseOff();
  }
 for(y=0;y<32;y++) for(x=0;x<32;x++) mask[(y<<5)+x]=0;
  for(y=0;y<32;y++) for(x=0;x<32;x++) {
   ny=y+(yy-y_old);
   nx=x+(xx-x_old);
   if((nx>=0&&nx<32)&&(ny>=0&&ny<32))
   if(!split) {if(tipo[(y<<5)+x]) mask[(ny<<5)+nx] = 1;}
   else {if(tipo[(y<<5)+(31-x)]) mask[(ny<<5)+nx] = 1;}
}
    for(y=0;y<32;y++)
     for(x=0;x<32;x++)
       if(!oldsplit) {
	  if(!mask[(y<<5)+x]&&(oldtipo[(y<<5)+x]))
	     if(x_old+x>31&&x_old+x<640) PPVGA(x_old+x,y_old+y,GetPixel(x_old+x,y_old+y,0));
       }
       else {
	  if(!mask[(y<<5)+x]&&(oldtipo[(y<<5)+(31-x)]))
	     if(x_old+x>31&&x_old+x<640) PPVGA(x_old+x,y_old+y,GetPixel(x_old+x,y_old+y,0));
       }
    for(y=0;y<32;y++)
     for(x=0;x<32;x++) {
      if(!split) {
	if(tipo[(y<<5)+x]) {
	  if(xx+x>31&&xx+x<640) {
            if(tipo[(y<<5)+x]>=208&&tipo[(y<<5)+x]<=211)
              PPVGA(xx+x,yy+y,tipo[(y<<5)+x]+paleta);
            else
              PPVGA(xx+x,yy+y,tipo[(y<<5)+x]);
          }
	}
      }
      else {
	if(tipo[(y<<5)+(31-x)]) {
	  if(xx+x>31&&xx+x<640) {
            if(tipo[(y<<5)+(31-x)]>=208&&tipo[(y<<5)+(31-x)]<=211)
              PPVGA(xx+x,yy+y,tipo[(y<<5)+(31-x)]+paleta);
            else
              PPVGA(xx+x,yy+y,tipo[(y<<5)+(31-x)]);
          }
	}
      }
    }
 if(UNMOUSE) MouseOn();
 if(UNETIQUETA) EtiquetaOn(mx,my-10);
 return(0);
}
void ia_Random(char curr) {
 if(rand()%100==0&&!iq) {
   sinf[curr].xx_dest = rand()%17+2;
   sinf[curr].yy_dest = rand()%13+1;
   sinf[curr].chase=0;
 }
}
void ia_Correr(char curr) {
 if(((int)sinf[0].xx-(int)sinf[curr].xx)<0)
   sinf[curr].xx_dest = sinf[curr].xx+rand()%10;
 else sinf[curr].xx_dest = sinf[curr].xx-rand()%10;
 if(((int)sinf[0].yy-(int)sinf[curr].yy)<0)
   sinf[curr].yy_dest = sinf[curr].yy+rand()%7;
 else sinf[curr].yy_dest = sinf[curr].yy-rand()%7;
 if(sinf[curr].xx_dest>19)sinf[curr].xx_dest=17;
 if(sinf[curr].xx_dest<2)sinf[curr].xx_dest=3;
 if(sinf[curr].yy_dest>15)sinf[curr].yy_dest=16;
 if(sinf[curr].yy_dest<1)sinf[curr].yy_dest=2;
 sinf[curr].chase=0;
}
void ia_Seguir(char curr) {
 if(!(rand()%50)) {
    if((rand()%3)) {
       if((rand()%2)==1) sinf[curr].xx_dest = sinf[0].xx+1;
       else sinf[curr].xx_dest = sinf[0].xx;
    }
    else sinf[curr].xx_dest = sinf[0].xx-1;
    if((rand()%3)) {
      if((rand()%3)||sinf[curr].xx_dest==sinf[0].xx) sinf[curr].yy_dest = sinf[0].yy+1;
      else sinf[curr].yy_dest = sinf[0].yy;
    }
    else sinf[curr].yy_dest = sinf[0].yy-1;
 }
 else {
   sinf[curr].xx_dest = sinf[0].xx;
   sinf[curr].yy_dest = sinf[0].yy;
 }
 if(sinf[curr].yy_dest>14) sinf[curr].yy_dest=14;
 if(sinf[curr].yy_dest<0)  sinf[curr].yy_dest=0;
 if(sinf[curr].xx_dest>19) sinf[curr].xx_dest=19;
 if(sinf[curr].xx_dest<1)  sinf[curr].xx_dest=1;
 if(iq!=2) sinf[curr].chase=1;
}
/* Funcion que sirve par que los sprites persigan a el heroe */
void seguir_heroe(void) {
int curr;
 for(curr=1;curr<MAX_GUYS;curr++) {
   /* El enemigo trata de ir a donde esta el heroe */
   if((sinf[curr].chase==1)&&(sinf[curr].cuarto!=cuarto_activo)&&sinf[curr].existe) {
     if(sinf[curr].cuarto==sinf_0_oldcuarto) {
       if(iq==2) {
	 sinf[curr].xx_dest=sinf_0_oldcuarto_xx;
	 sinf[curr].yy_dest=sinf_0_oldcuarto_yy;
	 if(sinf[curr].yy_dest>14) sinf[curr].yy_dest=14;
	 if(sinf[curr].yy_dest<0)  sinf[curr].yy_dest=0;
	 if(sinf[curr].xx_dest>19) sinf[curr].xx_dest=19;
	 if(sinf[curr].xx_dest<1)  sinf[curr].xx_dest=1;
       }
       else {
         ia_Random(curr);
       }
     }
     else sinf[curr].chase=0;  /* si no puede, desiste */
   }
   if((sinf[curr].existe)&&(!sinf[curr].proceso)&&(sinf[curr].cuarto==cuarto_activo)) {
     if(sinf[curr].tipo==2||sinf[curr].tipo==4) {
       if(iq&&((((abs((int)sinf[0].xx-(int)sinf[curr].xx) < 2)&&(abs((int)sinf[0].yy-(int)sinf[curr].yy) < 2))||iq==2))) {
         if(sinf[0].chase!=curr||rand()%20) ia_Seguir(curr);
         else ia_Correr(curr);
       }
       else {
         ia_Random(curr);
       }
     } /* Termina el tipo 2 y 4*/
     if(sinf[curr].tipo==3) {
       if((abs((int)sinf[0].xx-(int)sinf[curr].xx) < 4)&&
	  (abs((int)sinf[0].yy-(int)sinf[curr].yy) < 4)) {
         ia_Correr(curr);
       }
       else {
         ia_Random(curr);
       }
     } /* Termina el tipo 3 */
     if(sinf[curr].tipo==5) {
       ia_Random(curr);
     } /* Termina el tipo 5 */
   } /*Termina proceso... */
 } /* Termina el ciclo for */
}
/* Para renovar los sprites cada vez que iq sea igual a cero              */
void renova_sprites(void) {
char far *ptr;
int x,y;
char split, ssprite;
if((sinf[current].existe)&&(cuarto==cuarto_activo)) {
  if((sinf[current].proceso==16)||!(sinf[current].proceso&1)) {
   if(sinf[current].donde==1){split=0; ssprite=1;}
    else if(sinf[current].donde==2){split=0; ssprite=4;}
     else if(sinf[current].donde==3){split=0; ssprite=2;}
      else if(sinf[current].donde==4){split=0; ssprite=3;}
       else if(sinf[current].donde==5){split=0; ssprite=0;}
	else if(sinf[current].donde==6){split=1; ssprite=3;}
	 else if(sinf[current].donde==7){split=1; ssprite=2;}
	  else if(sinf[current].donde==8){split=1; ssprite=4;}

   if(sinf[current].tipo==1) ptr = sprite1+1024;
    else if(sinf[current].tipo==2) ptr = sprite2+1024;
     else if(sinf[current].tipo==3) ptr = sprite3+1024;
      else if(sinf[current].tipo==4) ptr = sprite4+1024;
       else if(sinf[current].tipo==5) ptr = sprite5+1024;
   ptr+=ssprite<<10;
   x=sinf[current].xx<<5;
   y=sinf[current].yy<<5;
   if(sinf[current].proceso==16)
     if(cuarto==cuarto_activo) movil(x,y,x,y,ptr+15360,ptr+15360,split,split,sinf[current].paleta);
   if((!sinf[current].proceso))
     if(cuarto==cuarto_activo) movil(x,y,x,y,ptr,ptr,split,split,sinf[current].paleta);
  }
}
}
/* Funcion para dibujar un sprite mientras golpea */
void golpea(char current, char tipo, char reset) {
static char oldproceso[MAX_GUYS];
char far *ptr;
char ssprite, split, p;
int x,y;
if(!reset) {
  if(sinf[current].proceso!=16) oldproceso[current]=sinf[current].proceso;
  if(sinf[current].proceso==0||sinf[current].proceso==16) {
     y=sinf[current].yy<<5;
     x=sinf[current].xx<<5;
     if(sinf[current].tipo==1)          ptr = sprite1+1024;
      else if(sinf[current].tipo==2)    ptr = sprite2+1024;
       else if(sinf[current].tipo==3)   ptr = sprite3+1024;
	else if(sinf[current].tipo==4)  ptr = sprite4+1024;
	 else if(sinf[current].tipo==5) ptr = sprite5+1024;
     if(sinf[current].donde==1)            { split=0; ssprite=1;}
      else if(sinf[current].donde==2)      { split=0; ssprite=4;}
       else if(sinf[current].donde==3)     { split=0; ssprite=2;}
	else if(sinf[current].donde==4)    { split=0; ssprite=3;}
	 else if(sinf[current].donde==5)   { split=0; ssprite=0;}
	  else if(sinf[current].donde==6)  { split=1; ssprite=3;}
	   else if(sinf[current].donde==7) { split=1; ssprite=2;}
	    else if(sinf[current].donde==8){ split=1; ssprite=4;}
     ptr+=ssprite<<10;
     if(tipo) {
       if(cuarto==cuarto_activo) movil(x,y,x,y,ptr+15360,ptr,split,split,sinf[current].paleta);
       sinf[current].proceso=16;
     }
     else {
       if(cuarto==cuarto_activo) movil(x,y,x,y,ptr,ptr+15360,split,split,sinf[current].paleta);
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
void mov_sprites(char reset) {
 char far *ptr;
 static struct {
 int x, y,cont, qspeed;
 } s[MAX_GUYS];
  int x, y, xpic, ypic, yk, xk;
  char split, ssprite, skip=0;
 if(!reset) {
  if(sinf[current].existe) {
   if(((sinf[current].proceso&4)||(sinf[current].proceso&1))&&(!(sinf[current].proceso&2))) {
     sinf[current].proceso|=1;
     if(s[current].cont==0) {
       s[current].y=sinf[current].yy<<5;
       s[current].x=sinf[current].xx<<5;
     }
     if(sinf[current].tipo==1)          ptr = sprite1+1024;
      else if(sinf[current].tipo==2)    ptr = sprite2+1024;
       else if(sinf[current].tipo==3)   ptr = sprite3+1024;
	else if(sinf[current].tipo==4)  ptr = sprite4+1024;
	 else if(sinf[current].tipo==5) ptr = sprite5+1024;

     if(sinf[current].donde==1)            { split=0; ssprite=1;         }
      else if(sinf[current].donde==2)      { split=0; ssprite=4; skip=1; }
       else if(sinf[current].donde==3)     { split=0; ssprite=2;         }
	else if(sinf[current].donde==4)    { split=0; ssprite=3; skip=1; }
	 else if(sinf[current].donde==5)   { split=0; ssprite=0;     	 }
	  else if(sinf[current].donde==6)  { split=1; ssprite=3; skip=1; }
	   else if(sinf[current].donde==7) { split=1; ssprite=2;         }
	    else if(sinf[current].donde==8){ split=1; ssprite=4; skip=1; }
	    /* skip sirve para hacer el movimiento hacia las esquinas un
	       poco mas lento y no se vea como que va mas rapido         */
     ptr+=ssprite<<10;
     if(s[current].cont>=32) {
       s[current].cont=0;
       sinf[current].proceso&=250;
       sinf[current].xx=s[current].x>>5;
       sinf[current].yy=s[current].y>>5;
     }
     else {
       if(s[current].qspeed >= 1) s[current].qspeed=0;
       else s[current].qspeed++;
       s[current].qspeed=rand()%(s[current].qspeed);
       if(!skip||s[current].qspeed==0) {
	 yk=s[current].y;
	 xk=s[current].x;
	 if(sinf[current].donde==1)            { s[current].y--;                 }
	  else if(sinf[current].donde==2)      { s[current].y--; s[current].x++; }
	   else if(sinf[current].donde==3)     { s[current].x++;                 }
	    else if(sinf[current].donde==4)    { s[current].y++; s[current].x++; }
	     else if(sinf[current].donde==5)   { s[current].y++;                 }
	      else if(sinf[current].donde==6)  { s[current].y++; s[current].x--; }
	       else if(sinf[current].donde==7) { s[current].x--;                 }
		else if(sinf[current].donde==8){ s[current].y--; s[current].x--; }
	 y=s[current].y;
	 x=s[current].x;
	 if(sinf[current].donde==1)            { xpic=x+16; ypic=y;    }
	  else if(sinf[current].donde==2)      { xpic=x+31; ypic=y;    }
	   else if(sinf[current].donde==3)     { xpic=x+31; ypic=y+16; }
	    else if(sinf[current].donde==4)    { xpic=x+31; ypic=y+31; }
	     else if(sinf[current].donde==5)   { xpic=x+16; ypic=y+31; }
	      else if(sinf[current].donde==6)  { xpic=x;    ypic=y+31; }
	       else if(sinf[current].donde==7) { xpic=x;    ypic=y+16; }
		else if(sinf[current].donde==8){ xpic=x;    ypic=y;    }
	 if(!mapa[((cuarto<<9)+(cuarto<<6))+6+((((((ypic>>5)<<4)+((ypic>>5)<<1)+(ypic>>5))+((xpic>>5)-1))<<1)+1)]) {
	     mapa[((cuarto<<9)+(cuarto<<6))+6+((((((ypic>>5)<<4)+((ypic>>5)<<1)+(ypic>>5))+((xpic>>5)-1))<<1)+1)]=current+99;
	 }
	   sinf[current].xx=xpic>>5;
	   sinf[current].yy=ypic>>5;
	   if(cuarto==cuarto_activo) {
	    if(s[current].cont==0) movil(xk,yk,x,y,ptr+5120,ptr,split, split,sinf[current].paleta);
	     else if(s[current].cont<4) movil(xk,yk,x,y,ptr+5120,ptr+5120,split, split,sinf[current].paleta);
	      else if(s[current].cont==4) movil(xk,yk,x,y,ptr,ptr+5120,split, split,sinf[current].paleta);
	       else if(s[current].cont<8) movil(xk,yk,x,y,ptr,ptr,split, split,sinf[current].paleta);
	        else if(s[current].cont==8) movil(xk,yk,x,y,ptr+10240,ptr,split, split,sinf[current].paleta);
		 else if(s[current].cont<12) movil(xk,yk,x,y,ptr+10240,ptr+10240,split, split,sinf[current].paleta);
		  else if(s[current].cont==12) movil(xk,yk,x,y,ptr,ptr+10240,split, split,sinf[current].paleta);
		   else if(s[current].cont<16) movil(xk,yk,x,y,ptr,ptr,split, split,sinf[current].paleta);
		    else if(s[current].cont==16) movil(xk,yk,x,y,ptr+5120,ptr,split, split,sinf[current].paleta);
		     else if(s[current].cont<20) movil(xk,yk,x,y,ptr+5120,ptr+5120,split, split,sinf[current].paleta);
		      else if(s[current].cont==20) movil(xk,yk,x,y,ptr,ptr+5120,split, split,sinf[current].paleta);
		       else if(s[current].cont<24) movil(xk,yk,x,y,ptr,ptr,split, split,sinf[current].paleta);
		        else if(s[current].cont==24) movil(xk,yk,x,y,ptr+10240,ptr,split, split,sinf[current].paleta);
			 else if(s[current].cont<28) movil(xk,yk,x,y,ptr+10240,ptr+10240,split, split,sinf[current].paleta);
			  else if(s[current].cont==28) movil(xk,yk,x,y,ptr,ptr+10240,split, split,sinf[current].paleta);
			   else movil(xk,yk,x,y,ptr,ptr,split, split,sinf[current].paleta);
      	   } /* Termina if(cuarto==cuarto_activo) */
	 s[current].cont++;
       } /* Termina if(qspeed==0) */
     } /* Termina if(cont<32) */
   } /* Termina if(proceso...) */
  } /* Termina if(existe) */
 } /* Termina el if(!reset) */
 else for(x=0;x<MAX_GUYS;x++) {
	s[x].x=0;
	s[x].y=0;
	s[x].cont=0;
	s[x].qspeed=0;
 }
} /* Termina funcion mov_sprites() */
/* Para girar un sprite en una misma celda; 'char vision' esta definido por:
		   8 1 2
		   7 S 3   S=Sprite
		   6 5 4                                                   */
void gira_sprites(char reset) {
static char oldproceso[MAX_GUYS];
static char qspeed[MAX_GUYS];
char far *ptr;
char far *kptr;
int x,y;
char split, ssprite;
char ksplit, kssprite;
char dir=0;
char difa, difb, p=0, q=0;
 if(!reset) {
   if(qspeed[current] >= 1) qspeed[current]=0;
   else qspeed[current]++;
   qspeed[current]=rand()%(qspeed[current]);
   if(qspeed[current]==0) {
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
       if(sinf[current].tipo==1) ptr = kptr = sprite1+1024;
	else if(sinf[current].tipo==2) ptr = kptr = sprite2+1024;
	 else if(sinf[current].tipo==3) ptr = kptr = sprite3+1024;
	  else if(sinf[current].tipo==4) ptr = kptr = sprite4+1024;
 	  else if(sinf[current].tipo==5) ptr = kptr = sprite5+1024;
       ptr+=ssprite<<10;
       kptr+=kssprite<<10;
       x=sinf[current].xx<<5;
       y=sinf[current].yy<<5;
       if(cuarto==cuarto_activo) movil(x,y,x,y,ptr,kptr,split,ksplit,sinf[current].paleta);
     } /* Termina if(donde != vision) */
     if((sinf[current].donde==sinf[current].vision)&&sinf[current].proceso==2)
       sinf[current].proceso=oldproceso[current];
   } /* Termina if(!qspeed) */
 } /* Termina if(!reset) */
 else for(p=0;p<MAX_GUYS;p++) {
	oldproceso[p]=0;
	qspeed[p]=0;
      }
} /* Termina funcion gira_sprites() */
void ataca(void) {
int xx,yy;
char posicion, vision;
vision=sinf[0].vision;
 if(!(sinf[0].proceso&1)) {
   for(posicion=0;posicion<8;posicion++) {
    xx=sinf[0].xx;
    yy=sinf[0].yy;
    if(++vision>8) vision=0;
    if(vision==1)            { xx;   yy--; }
     else if(vision==2)      { xx++; yy--; }
      else if(vision==3)     { xx++; yy;   }
       else if(vision==4)    { xx++; yy++; }
        else if(vision==5)   { xx;   yy++; }
         else if(vision==6)  { xx--; yy++; }
          else if(vision==7) { xx--; yy;   }
           else if(vision==8){ xx--; yy--; }
    if(mapa[((cuarto_activo<<9)+(cuarto_activo<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]>99) {
        sinf[0].chase=mapa[((cuarto_activo<<9)+(cuarto_activo<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]-99;
        break;
    }
   }
 }
 raw_key=0;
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
 static oldvidas=0;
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
void matenlo (void) {
if(sinf[current].chase&&sinf[current].cuarto!=cuarto_activo)
  sinf[current].chase=0;

if(current&&sinf[current].chase&&sinf[current].existe!=2&&sinf[current].existe) {
 if(((sinf[current].xx+1==sinf[current].xx_dest) ||(sinf[current].xx-1==sinf[current].xx_dest)||(sinf[current].xx==sinf[current].xx_dest)) &&
    ((sinf[current].yy+1==sinf[current].yy_dest) ||(sinf[current].yy-1==sinf[current].yy_dest)||(sinf[current].yy==sinf[current].yy_dest))) {
    if(!(sinf[current].proceso&1)) {
      cambia_vision(current);
      sinf[current].proceso&=251;
    }
    if(sinf[current].vision==sinf[current].donde) {
      if(rand()%3==0) {
        p_hit[current]=iq_hit;
        golpea(current,1,0);
      }
      else golpea(current,0,0);
      if(rand()%40==0) {
	if(sinf[0].energia--<=1) {
	  sinf[0].energia=113;
	  sinf[current].chase=0;
	  if(sinf_0_vidas--<=1){
	    opciones_muerto();
	  }
	}
      }
    }
 }
}
}
void Pauli(void) {
int xxx,yyy,xx,yy;
 if(!(sinf[current].proceso&1)) {
   yyy=sinf[current].yy;
   xxx=sinf[current].xx;
   /* Esta parte se hace debido a que podria ser que dos sprites ocuparan el
      mismo espacio; y esto viola el principio de exclusion de Pauli:       */
   if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yyy<<4)+(yyy<<1)+yyy)+(xxx-1))<<1)+1)]!=current+99) {
     sinf[current].proceso=4;
     yy=yyy-1;
     xx=xxx-1;
     if(!mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]) goto next;
     yy=yyy-1;
     xx=xxx;
     if(!mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]) goto next;
     yy=yyy-1;
     xx=xxx+1;
     if(!mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]) goto next;
     yy=yyy;
     xx=xxx-1;
     if(!mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]) goto next;
     yy=yyy;
     xx=xxx+1;
     if(!mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]) goto next;
     yy=yyy+1;
     xx=xxx-1;
     if(!mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]) goto next;
     yy=yyy+1;
     xx=xxx;
     if(!mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]) goto next;
     yy=yyy+1;
     xx=xxx+1;
     if(!mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]) goto next;
     xx=xxx+((rand()%3)-1);
     yy=yyy+((rand()%3)-1);
next:
     if(sinf[current].xx!=sinf[current].xx_old) xx=sinf[current].xx_old;
     if(sinf[current].yy!=sinf[current].yy_old) yy=sinf[current].yy_old;
     if(!mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]) {
       if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yyy<<4)+(yyy<<1)+yyy)+(xxx-1))<<1)+1)]<99) {
         sinf[current].xx_dest=xx;
         sinf[current].yy_dest=yy;
       }
       else {
         sinf[mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yyy<<4)+(yyy<<1)+yyy)+(xxx-1))<<1)+1)]].xx_dest=xx;
         sinf[mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yyy<<4)+(yyy<<1)+yyy)+(xxx-1))<<1)+1)]].yy_dest=yy;
       }
     }
   } /* Termina if(current+99!=current+99) */
 }
}
 /* Funcion que hace los cambios necesarios en el sprite actual */
void ajusta_sprites(void) {
char pared=0;
char vis, gema;
int xx,yy,xxx,yyy;
 if(!(sinf[current].proceso&1)) {
   cambia_vision(current);
 }
 if(sinf[current].proceso!=2) sinf[current].proceso|=4;
   /* Si hay paredes, detente  */
   if(sinf[current].vision==1)            { yy=sinf[current].yy-1; xx=sinf[current].xx;}
    else if(sinf[current].vision==2)      { yy=sinf[current].yy-1; xx=sinf[current].xx+1;}
     else if(sinf[current].vision==3)     { yy=sinf[current].yy;   xx=sinf[current].xx+1;}
      else if(sinf[current].vision==4)    { yy=sinf[current].yy+1; xx=sinf[current].xx+1;}
       else if(sinf[current].vision==5)   { yy=sinf[current].yy+1; xx=sinf[current].xx;}
	else if(sinf[current].vision==6)  { yy=sinf[current].yy+1; xx=sinf[current].xx-1;}
	 else if(sinf[current].vision==7) { yy=sinf[current].yy;   xx=sinf[current].xx-1;}
	  else if(sinf[current].vision==8){ yy=sinf[current].yy-1; xx=sinf[current].xx-1;}
   gema=mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)];
   if((gema>=80&&gema<=83) && current==0) {
     /* Borra la gema del dibujo: */
     PutSprite(mapa[(cuarto<<9)+(cuarto<<6)],xx,yy,0,32);
     PutSprite(mapa[(cuarto<<9)+(cuarto<<6)],xx,yy,1,32);
     PutSprite((mapa[((cuarto<<9)+(cuarto<<6))+6+((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)]),xx,yy,0,32);
     PutSprite((mapa[((cuarto<<9)+(cuarto<<6))+6+((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)]),xx,yy,1,32);
     /* Borra la gema del mapa: */
     mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]=0;
     /* Escribe la gema en la variable */
     gemas[gema-80]=1;
   }
   yyy=sinf[current].yy_old;
   xxx=sinf[current].xx_old;
   if((xx!=xxx)||(yy!=yyy)) {
     if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yyy<<4)+(yyy<<1)+yyy)+(xxx-1))<<1)+1)]==current+99) {
       mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yyy<<4)+(yyy<<1)+yyy)+(xxx-1))<<1)+1)]=0;
     }
   }
   yyy=sinf[current].yy;
   xxx=sinf[current].xx;
   if(!mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yyy<<4)+(yyy<<1)+yyy)+(xxx-1))<<1)+1)]) {
       mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yyy<<4)+(yyy<<1)+yyy)+(xxx-1))<<1)+1)]=current+99;
   }

   sinf[current].yy_old=yyy;
   sinf[current].xx_old=xxx;
   if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)])
     if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]!=current+99) pared=1;
   if(pared) {
     pared=0;
     vis=0;
     if(sinf[current].vision==2) {yy=sinf[current].yy-1;xx=sinf[current].xx;vis=1;}
      else if(sinf[current].vision==4) {yy=sinf[current].yy+1;xx=sinf[current].xx;vis=5;}
       else if(sinf[current].vision==6) {yy=sinf[current].yy+1;xx=sinf[current].xx;vis=5;}
	else if(sinf[current].vision==8) {yy=sinf[current].yy-1;xx=sinf[current].xx;vis=1;}
     if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)])
       if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]!=current+99) pared=1;
     if(pared) {
       pared=0;
       vis=0;
       if(sinf[current].vision==2) {yy=sinf[current].yy;xx=sinf[current].xx+1;vis=3;}
	else if(sinf[current].vision==4) {yy=sinf[current].yy;xx=sinf[current].xx+1;vis=3;}
	 else if(sinf[current].vision==6) {yy=sinf[current].yy;xx=sinf[current].xx-1;vis=7;}
	  else if(sinf[current].vision==8) {yy=sinf[current].yy;xx=sinf[current].xx-1;vis=7;}
       if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)])
	 if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1)]!=current+99) pared=1;
      }
      if(!pared) {
        if(!(sinf[current].proceso&1)) sinf[current].vision=vis;
        else pared=1;
      }
   } /* termina if(pared) */
   if((sinf[current].xx_dest==sinf[current].xx)&&
   (sinf[current].yy_dest==sinf[current].yy)) pared=1;
   if(pared)
     sinf[current].proceso&=251;
   matenlo();
} /* Termina funcion ajusta_sprites() */

/* Funcion que carga un mapa de bits a pantalla virtual  */
void load_BMP(char *nombre, char paleta, p_rec v_paleta) {
FILE *archivo;
if ((archivo = fopen(nombre, "rb")) == NULL) {
   SetTxt();
   fprintf(stderr, "\nERROR: No se encuentra o da¤ada la imagen\n");
   Termina(0); }
fread(v_buffer1, 65535u, 1, archivo);
fread(v_buffer1+65535u, 1, 1, archivo);
fread(v_buffer2, 65535u, 1, archivo);
fread(v_buffer2+65535u, 1, 1, archivo);
fread(v_buffer3, 65535u, 1, archivo);
fread(v_buffer3+65535u, 1, 1, archivo);
fread(v_buffer4, 65535u, 1, archivo);
fread(v_buffer4+65535u, 1, 1, archivo);
fread(v_buffer5, 45056u, 1, archivo);
if(paleta) {
  fread(v_paleta, 768, 1, archivo);
}
fclose(archivo);
}
/* Funcion que checa si se cambio el cuarto de un personaje */
void cambio_de_cuarto(void) {
int oldx,oldy;
oldx=sinf[current].xx;
oldy=sinf[current].yy;
if(sinf[current].existe!=2) {
  if(cuarto!=cuarto_activo&&cuarto==sinf_0_oldcuarto) {
    if(sinf[current].xx<=1&&sinf[current].xx_dest<=1) {
       sinf[current].cuarto=mapa[((cuarto<<9)+(cuarto<<6))+INDEX_LEFT+1];
       sinf[current].xx=19;sinf[current].xx_dest=19; sinf[current].xx_old=19;
     }
     else if(sinf[current].xx>=19&&sinf[current].xx_dest>=19) {
	    sinf[current].cuarto=mapa[((cuarto<<9)+(cuarto<<6))+INDEX_RIGHT+1];
	    sinf[current].xx=1; sinf[current].xx_dest=1; sinf[current].xx_old=1;
	  }
	  else if(sinf[current].yy<=0&&sinf[current].yy_dest<=0) {
		 sinf[current].cuarto=mapa[((cuarto<<9)+(cuarto<<6))+INDEX_UP+1];
		 sinf[current].yy=14;sinf[current].yy_dest=14; sinf[current].yy_old=14;
	       }
	       else if(sinf[current].yy>=14&&sinf[current].yy_dest>=14) {
		      sinf[current].cuarto=mapa[((cuarto<<9)+(cuarto<<6))+INDEX_DOWN+1];
		      sinf[current].yy=0; sinf[current].yy_dest=0; sinf[current].yy_old=0;
		    }
    if(cuarto!=sinf[current].cuarto) {
      if(mapa[((sinf[current].cuarto<<9)+(sinf[current].cuarto<<6))+6+(((((sinf[current].yy<<4)+(sinf[current].yy<<1)+sinf[current].yy)+(sinf[current].xx-1))<<1)+1)]) {
        sinf[current].cuarto=cuarto;
        sinf[current].xx=oldx;
        sinf[current].yy=oldy;
        sinf[current].xx_old=oldx;
        sinf[current].yy_old=oldy;
        sinf[current].xx_dest=oldx;
        sinf[current].yy_dest=oldy;
        sinf[current].chase=1;
      }
    }
    if(cuarto!=sinf[current].cuarto) {
      sinf[current].proceso&250;
      clean_cuarto(cuarto);
    }
  }
}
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
   SplitToVGA();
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
 SplitToVGA();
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
 SplitToVGA();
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
    SplitToVGA();
    MouseOn();
  }
  raw_key=0;
  boton_pressed=0;
}
void Ayuda(void) {

}
void Guardar(void) {
int cont;
for(cont=0;cont<NUM_CUARTOS;cont++)
  clean_cuarto(cont);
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
    if(tecla == 23) Reiniciar("MAPA.DAT"); /* I */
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
char curr;
     /* Que hacer con el teclado: */
     if(!(sinf[0].proceso&1)) {
       if(key_table[INDEX_RIGHT])  sinf[0].xx_dest = sinf[0].xx+1;
       if(key_table[INDEX_LEFT])   sinf[0].xx_dest = sinf[0].xx-1;
       if(key_table[INDEX_UP])     sinf[0].yy_dest = sinf[0].yy-1;
       if(key_table[INDEX_DOWN])   sinf[0].yy_dest = sinf[0].yy+1;
       if(sinf[0].xx_old==1||sinf[0].xx_old==19||sinf[0].yy_old==0||sinf[0].yy_old==14) {
	 if(sinf[0].xx_dest>=20)   { nueva=1; sinf[0].xx_dest=19; }
	 if(sinf[0].xx_dest<=0)    { nueva=1; sinf[0].xx_dest=1; }
	 if(sinf[0].yy_dest>=15)   { nueva=1; sinf[0].yy_dest=14; }
	 if(sinf[0].yy_dest<=(-1)) { nueva=1; sinf[0].yy_dest=0; }
       }

     }
     /* Que hacer con el mouse: */
     curr = mapa[((cuarto_activo<<9)+(cuarto_activo<<6))+6+((((((my>>1)&0xfff0)+((my>>4)&0xfffe)+(my>>5))+((mx>>5)-1))<<1)+1)];
     if(curr>99) {                    /* Si hay un personaje en mapa[curr]: */
       cambio=1;                      /* Cambiar el curso; y si se presiona */
       if(mb&1) sinf[0].chase=curr-99;/* el mouse izq., ir tras el personaje*/
     }
     else cambio=0;                   /* sino, el cursor normal queda puesto*/

     if(mx==0||mx==640) cambio=2;           /* Para que el cursor del mouse */
     if(my==0||my==480) cambio=2;           /* cambie en los bordes         */
     if((mb&1) && cambio!=1) {              /* Si se presiona el boton izq.:*/
       if(mx>=32||mx==0) {
	 sinf[0].xx_dest=mx_celda;
	 if(mx==0) sinf[0].xx_dest=1;
	 sinf[0].yy_dest=my_celda;
	 sinf[0].proceso&=251;
	 sinf[0].chase=0;
       }
       else {
	 checa_boton();
       }
       if(mx==0) nueva=1;
       if(mx==640) nueva=1;
       if(my==0) nueva=1;
       if(my==480) nueva=1;
     }
     if(mb&2) {
       sinf[0].chase=0;
       if(!sinf[0].proceso) {
	 sinf[0].xx_dest=mx_celda;
	 sinf[0].yy_dest=my_celda;
	 cambia_vision(0);
	 sinf[0].xx_dest=sinf[0].xx;
	 sinf[0].yy_dest=sinf[0].yy;
	 sinf[0].proceso=2;
       }
       else {
	 sinf[0].xx_dest=sinf[0].xx;
	 sinf[0].yy_dest=sinf[0].yy;
	 sinf[0].proceso&=251;
       }
     }
     if(mb||(sinf[0].proceso!=0&&sinf[0].proceso!=2)) iq_heroe=0;
     if(iq_heroe>=800&&!sinf[0].proceso) {
       iq_heroe=700;
       sinf[0].vision=rand()%8+1;
       sinf[0].proceso=2;
     }
     if(sinf[0].chase&&sinf[sinf[0].chase].existe!=2&&!sinf[0].proceso) {
       if(sinf[sinf[0].chase].cuarto == cuarto_activo) {
	 sinf[0].xx_dest=sinf[sinf[0].chase].xx;
	 sinf[0].yy_dest=sinf[sinf[0].chase].yy;
	 if(((sinf[0].xx+1==sinf[0].xx_dest) ||(sinf[0].xx-1==sinf[0].xx_dest)||(sinf[0].xx==sinf[0].xx_dest)) &&
	    ((sinf[0].yy+1==sinf[0].yy_dest) ||(sinf[0].yy-1==sinf[0].yy_dest)||(sinf[0].yy==sinf[0].yy_dest))) {
	   cambia_vision(0);
	   if(sinf[0].vision==sinf[0].donde) {
             if(rand()%4!=0) {
               p_hit[0]=iq_hit;
               golpea(0,1,0);
             }
             else golpea(0,0,0);
	     if(rand()%(95-sinf_0_powr)==0) {
               p_hit[0]=iq_hit;
               if(key_table[INDEX_TAB])	sinf[sinf[0].chase].energia=1;
	       if(sinf[sinf[0].chase].energia--<=1) {
		sinf[sinf[0].chase].existe=2;
		sinf[0].chase=0;
		sinf[sinf[0].chase].chase=0;
	       }
	     }
	   }
	 }
       }
       else sinf[0].chase=0;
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
}
void cuarto_heroe(void) {
     if(sinf[0].xx_old<=1&&sinf[0].xx_dest<=1&&nueva) {
       sinf_0_oldcuarto_xx=1;
       sinf_0_oldcuarto_yy=sinf[0].yy;
       nuevocuarto=mapa[((cuarto_activo<<9)+(cuarto_activo<<6))+INDEX_LEFT+1];
       stop=1;sinf[0].xx=19;sinf[0].xx_dest=19; sinf[0].xx_old=19;
     }
     else if(sinf[0].xx_old>=19&&sinf[0].xx_dest>=19&&nueva) {
	    sinf_0_oldcuarto_xx=19;
	    sinf_0_oldcuarto_yy=sinf[0].yy;
	    nuevocuarto=mapa[((cuarto_activo<<9)+(cuarto_activo<<6))+INDEX_RIGHT+1];
	    stop=1;sinf[0].xx=1; sinf[0].xx_dest=1; sinf[0].xx_old=1;
	  }
	  else if(sinf[0].yy_old<=0&&sinf[0].yy_dest<=0&&nueva) {
		 sinf_0_oldcuarto_xx=sinf[0].xx;
		 sinf_0_oldcuarto_yy=0;
		 nuevocuarto=mapa[((cuarto_activo<<9)+(cuarto_activo<<6))+INDEX_UP+1];
		 stop=1;sinf[0].yy=14;sinf[0].yy_dest=14; sinf[0].yy_old=14;
	       }
	       else if(sinf[0].yy_old>=14&&sinf[0].yy_dest>=14&&nueva) {
		      sinf_0_oldcuarto_xx=sinf[0].xx;
		      sinf_0_oldcuarto_yy=14;
		      nuevocuarto=mapa[((cuarto_activo<<9)+(cuarto_activo<<6))+INDEX_DOWN+1];
		      stop=1;sinf[0].yy=0; sinf[0].yy_dest=0; sinf[0].yy_old=0;
		    }
    if(nuevocuarto!=cuarto_activo) {
      if(mapa[((nuevocuarto<<9)+(nuevocuarto<<6))+6+(((((sinf[0].yy<<4)+(sinf[0].yy<<1)+sinf[0].yy)+(sinf[0].xx-1))<<1)+1)]) {
        nuevocuarto=cuarto_activo;
        sinf[0].xx=sinf_0_oldcuarto_xx;
        sinf[0].yy=sinf_0_oldcuarto_yy;
        sinf[0].xx_old=sinf_0_oldcuarto_xx;
        sinf[0].yy_old=sinf_0_oldcuarto_yy;
        sinf[0].xx_dest=sinf_0_oldcuarto_xx;
        sinf[0].yy_dest=sinf_0_oldcuarto_yy;
        sinf[0].proceso=0;
        nueva=0;
        stop=0;
      }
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
 InitBanks();
 InitButtons();
 FadeOut(9);
 SetVGA();
 MOUSE_ACTIVO=InitMouse();
 MouseSet(10);
FadeOut(0);
load_BMP("inicio.raw",1,v_paleta);
SplitToVGA();
FadeIn(0, v_paleta);
if(MOUSE_ACTIVO) PutTxt("Mouse Instalado",10,10,METAL,0,1);
else PutTxt("Mouse No instalado",10,10,METAL,0,1);

timer(5);
raw_key=0;            /* Espera una */
while((!raw_key)&&(!mb))
  MouseStat();        /* tecla.     */
SetMouse(320, 240);
while(!NULL) {
  FadeOut(0);
  PANTALLA=P_MAIN;
  main_opciones();
#if INICIA_JUEGO
int r;
sinf[0].xx_old=HEROE_X_INICIAL;
sinf[0].yy_old=HEROE_Y_INICIAL;
sinf[0].xx=HEROE_X_INICIAL;
sinf[0].yy=HEROE_Y_INICIAL;
sinf[0].xx_dest=HEROE_X_INICIAL;
sinf[0].yy_dest=HEROE_Y_INICIAL;
sinf[0].donde = 1;
sinf[0].vision = 1;
sinf[0].tipo=1;
sinf[0].existe=1;
sinf[0].cuarto=CUARTO_INICIAL;
cuarto_activo=CUARTO_INICIAL;
sinf_0_oldcuarto=CUARTO_INICIAL;
sinf_0_powr=90;
sinf_0_vidas=3;
sinf_0_oldcuarto_xx=HEROE_X_INICIAL;
sinf_0_oldcuarto_yy=HEROE_Y_INICIAL;
  for(r=1;r<MAX_GUYS;r++) {
    sinf[r].tipo=(rand()%4)+2;
    sinf[r].energia=rand()%50+50;
    sinf[r].paleta=(rand()%6)<<2;
  }
#endif
  TERMINADO=0;
  while(!TERMINADO) {
    mensaje("Espere por favor... Dibujando cuarto...",242);
    render_mapa(cuarto_activo);
    nuevocuarto=cuarto_activo;
    SplitToVGA();
    SetMouse((sinf[0].xx<<5)+15, (sinf[0].yy<<5)+15);
    MouseOn();
    /* Hacer reset a las variables necesarias:                               */
    current=0;
    nueva=0;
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
         IO_check();
         if(current==0) cuarto_heroe();
         if(sinf[current].proceso!=16) {
           if(stop==1) break;
           if(sinf[current].xx_dest<1)  sinf[current].xx_dest=1;
           if(sinf[current].xx_dest>19) sinf[current].xx_dest=19;
           if(sinf[current].yy_dest<0)  sinf[current].yy_dest=0;
           if(sinf[current].yy_dest>14) sinf[current].yy_dest=14;
           seguir_heroe();
           if(!(sinf[current].proceso)||current) ajusta_sprites();
           Pauli();
           gira_sprites(0);
           mov_sprites(0);
           kill(current);
           gemas_completas(0);
           if(!(sinf[current].proceso&1)) cambio_de_cuarto();
         }
         else if(abs(iq_hit-p_hit[current])>30) golpea(current,0,0);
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
      q2=((cuarto<<9)+(cuarto<<6))+6+((((yy<<4)+(yy<<1)+yy)+xx)<<1);
      if(mapa[q2+1]==15) {
	lugar=0;
	if(yy-1>=0) {
	  q=((cuarto<<9)+(cuarto<<6))+6+((((((yy-1)<<4)+((yy-1)<<1)+(yy-1))+xx)<<1)+1);
	  if((!(mapa[q]&224))&&(mapa[q]&31)) lugar=lugar|8;
	}
	if(xx-1>=0) {
	  q=((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1)+1);
	  if((!(mapa[q]&224))&&(mapa[q]&31)) lugar=lugar|4;
	}
	if(yy+1<15) {
	  q=((cuarto<<9)+(cuarto<<6))+6+((((((yy+1)<<4)+((yy+1)<<1)+(yy+1))+xx)<<1)+1);
	  if((!(mapa[q]&224))&&(mapa[q]&31)) lugar=lugar|2;
	}
	if(xx+1<19) {
	  q=((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+(xx+1))<<1)+1);
	  if((!(mapa[q]&224))&&(mapa[q]&31)) lugar=lugar|1;
	}
	if(lugar) mapa[q2+1]=lugar;
	else mapa[q2+1]=16;
      }
      if(mapa[q2]==15) {
	if(xx-1>=0&&yy-1>=0) {
	  q=((cuarto<<9)+(cuarto<<6))+6+(((((yy-1)<<4)+((yy-1)<<1)+(yy-1))+(xx-1))<<1); mapa[q] = mapa[q]|1;
	}
	if(yy-1>=0) {
	  q=((cuarto<<9)+(cuarto<<6))+6+(((((yy-1)<<4)+((yy-1)<<1)+(yy-1))+xx)<<1);     mapa[q] = mapa[q]|3;
	}
	if(xx+1<19&&yy-1>=0) {
	 q=((cuarto<<9)+(cuarto<<6))+6+(((((yy-1)<<4)+((yy-1)<<1)+(yy-1))+(xx+1))<<1); mapa[q] = mapa[q]|2;
	}

	if(xx-1>=0) {
	  q=((cuarto<<9)+(cuarto<<6))+6+((((yy<<4)+(yy<<1)+yy)+(xx-1))<<1); mapa[q] = mapa[q]|9;
	}
	if(xx+1<19) {
	  q=((cuarto<<9)+(cuarto<<6))+6+((((yy<<4)+(yy<<1)+yy)+(xx+1))<<1); mapa[q] = mapa[q]|6;
	}

	if(xx-1>=0&&yy+1<15) {
	  q=((cuarto<<9)+(cuarto<<6))+6+(((((yy+1)<<4)+((yy+1)<<1)+(yy+1))+(xx-1))<<1); mapa[q] = mapa[q]|8;
	}
	if(yy+1<15) {
	  q=((cuarto<<9)+(cuarto<<6))+6+(((((yy+1)<<4)+((yy+1)<<1)+(yy+1))+xx)<<1);     mapa[q] = mapa[q]|12;
	}
	if(xx+1<19&&yy+1<15) {
	  q=((cuarto<<9)+(cuarto<<6))+6+(((((yy+1)<<4)+((yy+1)<<1)+(yy+1))+(xx+1))<<1); mapa[q] = mapa[q]|4;
	}
      }
    }
}
}

/* Funcion para dibujar todo el mapa en pantalla virtual                 */
void render_mapa(char cuarto) {
int xx,yy, cont;
   /* Es cuarto oscuro? */
  dark=0;
  if(mapa[(cuarto<<9)+(cuarto<<6)]==32) dark=1;
   /* Se dibuja el piso */
  for(xx=0;xx<19;xx++)
   for(yy=0;yy<15;yy++)
    PutSprite(mapa[(cuarto<<9)+(cuarto<<6)],xx+1,yy,0,32);
   /* Enmarca el piso para dar efecto de desvanecido en las orillas */
  enmarca(32,0,640,480,0,4,0);
   /* RENDER Sprites en primer plano */
  for(yy=0;yy<15;yy++)
    for(xx=0;xx<19;xx++) {
      PutSprite((mapa[((cuarto<<9)+(cuarto<<6))+6+((((yy<<4)+(yy<<1)+yy)+xx)<<1)]),xx+1,yy,0,32);
    }
  for(cont=0;cont<5;cont++) {
    xx=rand()%17;
    yy=rand()%13;
    if(!(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+xx)<<1)+1)]))
      PutSprite(71,xx+1,yy,0,32);
  }
   /* RENDER Sprites en segundo plano */
  for(yy=0;yy<15;yy++)
    for(xx=0;xx<19;xx++) {
      if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+xx)<<1)+1)]<84)
	PutSprite((mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+xx)<<1)+1)])+36,xx+1,yy,0,32);
    }
}
void acomoda_personajes(void) {
int xx, yy;
char cuarto, personaje;
   /* Acomodando personajes en el mapa */
 for(xx=0;xx<MAX_GUYS;xx++) sinf[xx].existe=0;
 for(cuarto=0;cuarto <NUM_CUARTOS;cuarto++) {
  for(yy=0;yy<15;yy++)
    for(xx=0;xx<19;xx++) {
      personaje = mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+xx)<<1)+1)];
      if(personaje >= 99) {
	  personaje-=99;
	  mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+xx)<<1)+1)]=0;
	  sinf[personaje].xx=xx+1;
	  sinf[personaje].yy=yy;
	  sinf[personaje].xx_old=xx+1;
	  sinf[personaje].yy_old=yy;
	  sinf[personaje].xx_dest=xx+1;
	  sinf[personaje].yy_dest=yy;
	  sinf[personaje].donde = (rand()%8)+1;
	  sinf[personaje].vision = (rand()%8)+1;
	  sinf[personaje].existe=1;
	  sinf[personaje].proceso=0;
	  sinf[personaje].cuarto=cuarto;
      }
    }
 }
}
/* Funcion para limpiar un cuarto */
void clean_cuarto(char cuarto) {
int xx,yy;
char personaje;
  for(yy=0;yy<15;yy++)
    for(xx=0;xx<19;xx++)
      if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+xx)<<1)+1)]>=99) {
	 mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+xx)<<1)+1)]=0;
      }
  for(personaje=0;personaje<MAX_GUYS;personaje++)
    if(sinf[personaje].cuarto==cuarto&&sinf[personaje].existe) {
      xx=sinf[personaje].xx-1;
      yy=sinf[personaje].yy;
      if(!mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+xx)<<1)+1)])
	mapa[((cuarto<<9)+(cuarto<<6))+6+(((((yy<<4)+(yy<<1)+yy)+xx)<<1)+1)]=personaje+99;
      sinf[personaje].xx_old=sinf[personaje].xx;
      sinf[personaje].yy_old=sinf[personaje].yy;
      sinf[personaje].xx_dest=sinf[personaje].xx;
      sinf[personaje].yy_dest=sinf[personaje].yy;
    }
}

/* Funcion que sirve para reservar memoria para los sprites                */
/* Aqui se aloja la memoria necesaria para todo                            */
void reserva_memoria(void) {
 if(farcoreleft()<REAL_MEM_NEEDED) {
   printf("No hay suficiente memoria para correr el juego\n");
   printf("Se necesitan al menos %dKb de memoria libre.\n",MEM_NEEDED);
   exit(1000);
 }
 /* Reservando memoria para la pantalla virtual:                              */
 if(!(v_buffer1 = (char far *)farmalloc(65536l)))ERROR(1,1); /* Primer banco  */
 if(!(v_buffer2 = (char far *)farmalloc(65536l)))ERROR(1,1); /* Segundo banco */
 if(!(v_buffer3 = (char far *)farmalloc(65536l)))ERROR(1,1); /* Tercer banco  */
 if(!(v_buffer4 = (char far *)farmalloc(65536l)))ERROR(1,1); /* Cuaerto banco */
 if(!(v_buffer5 = (char far *)farmalloc(0xB000)))ERROR(1,1); /* Quinto banco  */
 if(!(banks = (int far *)farmalloc(960)))ERROR(1,2);

 /* Reservando memoria para los sprites:                                      */
 /* los sprites son de 32x32 bytes, en cuatro posiciones y cinco direcciones
    cada uno 32x32x4x5, esto mas un sprite extra mas para futuras expansiones */
 if(!(sprite1 = (char far *)farmalloc(21504)))ERROR(1,3);
 if(!(sprite2 = (char far *)farmalloc(21504)))ERROR(1,4);
 if(!(sprite3 = (char far *)farmalloc(21504)))ERROR(1,5);
 if(!(sprite4 = (char far *)farmalloc(21504)))ERROR(1,6);
 if(!(sprite5 = (char far *)farmalloc(21504)))ERROR(1,7);
 if(!(sprite6 = (char far *)farmalloc(4096)))ERROR(1,8);

 /* Reservando memoria para los datos del mapa:                               */
 if(!(mapa = (char *)malloc(18432)))ERROR(1,9);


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
/* Funcion para abrir un juego deseado */
void abre_mapa(char *filename) {
FILE *archivo;
if ((archivo = fopen(filename, "rb")) == NULL) {
   SetTxt();
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado el archivo de mapas\n");
   Termina(0);
}
fread(mapa, ((NUM_CUARTOS<<9)+(NUM_CUARTOS<<6)), 1, archivo);
fread(&cuarto_activo, sizeof(cuarto_activo), 1, archivo);
fread(sinf, sizeof(tipos)*MAX_GUYS, 1, archivo);
fread(&sinf_0_vidas, sizeof(sinf_0_vidas), 1, archivo);
fread(&sinf_0_powr, sizeof(sinf_0_powr), 1, archivo);
fread(gemas, sizeof(gemas), 1, archivo);
nuevocuarto=cuarto_activo;
fclose(archivo);
}
/* Funcion para guardar el juego */
void save_mapa(char *filename) {
FILE *archivo;
if ((archivo = fopen(filename, "wb")) == NULL) {
   SetTxt();
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado el archivo de mapas\n");
   raw_key=0;
   while(!raw_key);
   Termina(0);
}
fwrite(mapa, ((NUM_CUARTOS<<9)+(NUM_CUARTOS<<6)), 1, archivo);
fwrite(&cuarto_activo, sizeof(cuarto_activo), 1, archivo);
fwrite(sinf, sizeof(tipos)*MAX_GUYS, 1, archivo);
fwrite(&sinf_0_vidas, sizeof(sinf_0_vidas), 1, archivo);
fwrite(&sinf_0_powr, sizeof(sinf_0_powr), 1, archivo);
fwrite(gemas, sizeof(gemas), 1, archivo);
fclose(archivo);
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
  int xpic, ypic;
  if(sinf[personaje].existe==2&&!(sinf[personaje].proceso&1)) {
   sinf[personaje].existe=0;
   sinf[personaje].proceso=0;
   sinf[personaje].chase=0;
   sinf[personaje].energia=0;
   xpic=sinf[personaje].xx;
   ypic=sinf[personaje].yy;
   PutSprite(75,xpic,ypic,1,32);
   if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((ypic<<4)+(ypic<<1)+ypic)+(xpic-1))<<1)+1)]==personaje+99) {
      mapa[((cuarto<<9)+(cuarto<<6))+6+(((((ypic<<4)+(ypic<<1)+ypic)+(xpic-1))<<1)+1)]=0;
   }
   xpic=sinf[personaje].xx_old;
   ypic=sinf[personaje].yy_old;
   PutSprite(75,xpic,ypic,1,32);
   if(mapa[((cuarto<<9)+(cuarto<<6))+6+(((((ypic<<4)+(ypic<<1)+ypic)+(xpic-1))<<1)+1)]==personaje+99) {
      mapa[((cuarto<<9)+(cuarto<<6))+6+(((((ypic<<4)+(ypic<<1)+ypic)+(xpic-1))<<1)+1)]=0;
   }
  }
} /* Termina funcion kill() */

/* Funcion que sirve para leer de los archivos del juego, los datos necesarios*/
void abre_archivos(void) {
FILE *archivo;
/* Abriendo archivos de sprites moviles */
if ((archivo = fopen("S1.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado S1.RAW\n");
   exit(1000); }
fread(sprite1, 21504, 1, archivo);
fclose(archivo);
if ((archivo = fopen("S2.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado S2.RAW\n");
   exit(1000); }
fread(sprite2, 21504, 1, archivo);
fclose(archivo);
if ((archivo = fopen("S3.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado S3.RAW\n");
   exit(1000); }
fread(sprite3, 21504, 1, archivo);
fclose(archivo);
if ((archivo = fopen("S4.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado S4.RAW\n");
   exit(1000); }
fread(sprite4, 21504, 1, archivo);
fclose(archivo);
if ((archivo = fopen("S5.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado S5.RAW\n");
   exit(1000); }
fread(sprite5, 21504, 1, archivo);
fclose(archivo);
if ((archivo = fopen("S6.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado S6.RAW\n");
   exit(1000); }
fread(sprite6, 4096, 1, archivo);
fclose(archivo);

/* Abriendo archivo de fuentes */
if ((archivo = fopen("FONT.CHS", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado FONT.CHS\n");
   exit(1000); }
fread(font, 4096, 1, archivo);
fclose(archivo);

/* Abriendo botones */
if ((archivo = fopen("BOTONES.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado BOTONES.RAW\n");
   exit(1000); }
fread(botones, 684, 1, archivo);
fclose(archivo);

/* Abriendo archivo de sprites de suelo */
if ((archivo = fopen("LAND.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado LAND.RAW\n");
   exit(1000); }
fread(land, 13312, 1, archivo);
fclose(archivo);

/* Abriendo archivo de sprites de paredes */
if ((archivo = fopen("ROCK.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado ROCK.RAW\n");
   exit(1000); }
fread(rock, 17408, 1, archivo);
fclose(archivo);
/* Abriendo archivo de sprites de arboles */
if ((archivo = fopen("TREE.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado TREE.RAW\n");
   exit(1000); }
fread(tree, 3072, 1, archivo);
fclose(archivo);
/* Abriendo archivo de cursores de mouse */
if ((archivo = fopen("CURSOR.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado CURSOR.RAW\n");
   exit(1000); }
fread(v_mouse, 3072, 1, archivo);
fclose(archivo);
/* Abriendo archivo de logotipo del ITM */
if ((archivo = fopen("LOGO.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado LOGO.RAW\n");
   exit(1000); }
fread(logo, 16384, 1, archivo);
fclose(archivo);
/* Abriendo archivo con fondo para los menues */
if ((archivo = fopen("TILE.RAW", "rb")) == NULL) {
   fprintf(stderr, "\nERROR: No se encuentra o da¤ado TILE.RAW\n");
   exit(1000); }
fread(tile, 1024, 1, archivo);
fclose(archivo);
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
