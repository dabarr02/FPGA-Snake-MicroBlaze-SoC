
#include <stdio.h>
#include "lcd.h"
#include "leds_rgb.h"
#include "teclado_matriz.h"
#include "xparameters.h"
#include "xil_cache.h"
#include "xil_io.h"
#include "xil_types.h"
#include "ALTAVOZ.h"

#define CLEAR_DISPLAY_CMD 0x00000001
#define RETURN_HOME_CMD 0x00000002
#define WRITE_CMD 0x00000200
#define FIRST_ROW 0x00000080
#define SECOND_ROW 0x000000C0
#define retardo 100000
#define DISTANCIA_MINIMA 10

#define ARRIBA 2
#define ABAJO 5
#define IZQUIERDA 4
#define DERECHA 6
#define CONTINUAR 12 // Tecla C para continuar
#define COLOR_ROJO 0b0000000000001111
#define COLOR_GRIS  0b0000100010001000
#define COLOR_VERDE 0b0000000011110000
#define COLOR_NEGRO 0b0000000000000000
#define BASEVALUE 17
#define BLUE 1
#define GREEN 0
#define SCREEN_WIDTH 30
#define SCREEN_HEIGHT 30
#define MAX_SEGMENTS 90
// Direcciones del led RGB
#define RED_REGISTER_OFFSET 0x0
#define GREEN_REGISTER_OFFSET 0x4
#define BLUE_REGISTER_OFFSET 0x8
#define SILENCIO 	0x00000000
#define DO 			0x00000BAA
#define RE 			0x00000A64
#define MI 			0x00000942
#define FA 			0x000008BD
#define SOL 		0x000007C9
#define LA 			0x000006F0
#define SI 			0x0000062E

#define OCTAVA 	3

// Direcciones de los registros del teclado


// Direcciones de los registros del sensor de ultrasonidos
#define XPAR_ULTRASONIDOS_0_BASEADDR // Direccion base del registro del sensor

// DIrecciones de los registros de la pantalla LCD
#define XPAR_LCD_0_BASEADDR // Direccion base del registro de la pantalla LCD


struct SnakeSegment {
    s8 x;
    s8 y;
};

static struct SnakeSegment snake[MAX_SEGMENTS];
static u16 snake_length = 0;

u8 direction = 0;
u8 game_over = 0;
u8 score = 0;
u32 dificultad = 100000 ;
s16 appleX = 0;
s16 appleY = 0;
u8 sonido =0;
static int rng_seed = 1;


// La funciÃ³n recursiva se queda prÃ¡cticamente igual
// Asumimos que num es positivo.
void l2s_r (char **p, long int n)
{
    char d = (n % 10) + '0';

    // Primero recursiÃ³n (para ir al dÃ­gito mÃ¡s significativo)
    if (n >= 10) l2s_r (p, n / 10);

    // Al volver de la recursiÃ³n, escribimos el dÃ­gito y avanzamos el puntero
    *((*p)++) = d;
}

void LCD_enviarCMD ( u32 cmd ){
	LCD_mWriteReg(XPAR_LCD_0_S00_AXI_BASEADDR, 0, cmd);
}
void LCD_inicializa () {
	LCD_enviarCMD ( CLEAR_DISPLAY_CMD );
	LCD_enviarCMD ( RETURN_HOME_CMD ); // moverse al comienzo de la pantalla LCD
}
void retardoLCD(){
    for(int i=0;i<retardo;i++);
}

void escribir_score (int num) {
    // 1. AumentÃ© el buffer a 6 por seguridad (int de 16/32 bits puede superar 9999)
    char score[6] = {'A','A','A','A','A','A'};

    // 2. CREAMOS UN CURSOR: Un puntero que apunta al inicio del array
    char *cursor = score;

    // --- InicializaciÃ³n LCD (Tu cÃ³digo original) ---
    LCD_inicializa();
    retardoLCD(); // Asumo que tus retardos son suficientes para el controlador

    // Escribimos la palabra fija "SCORE"
    // Nota: AsegÃºrate de que 'WRITE_CMD + letra' sea la forma correcta
    // en tu driver para enviar DATOS ASCII y no comandos de control.
    const char *texto = "SCORE";
    while (*texto) {
        LCD_enviarCMD(WRITE_CMD + *texto++);
        retardoLCD();
    }

    // Separador visual (opcional)
    LCD_enviarCMD(WRITE_CMD + ' ');
    retardoLCD();

    // 3. LLAMADA CRÃ�TICA:
    // Pasamos la DIRECCIÃ“N DEL CURSOR (&cursor), no la del array.
    // AsÃ­ l2s_r puede modificar hacia dÃ³nde apunta 'cursor'.
    if (num == 0) {
        // Manejo explÃ­cito del 0 si es necesario, aunque l2s_r lo maneja bien
        l2s_r(&cursor, 0);
    } else {
        l2s_r(&cursor, num);
    }

    // 4. Imprimir el resultado
    // Recorremos el array original. Como 'cursor' se moviÃ³, usamos el Ã­ndice 'j'
    int j;
    for (j = 0; j < 6; j++) {
        // Si encontramos una 'A', significa que se acabÃ³ el nÃºmero
        if(score[j] == 'A') break;

        LCD_enviarCMD(WRITE_CMD + score[j]);
        retardoLCD();
    }
}

void actualizaScoreLCD(int score) {
    // Actualiza el valor del score en la pantalla LCD
    escribir_score(score);
}


void my_delay(int delay){
	int i, j;
	for (i=0; i<delay; i=i+1)
		for (j=0; j<500; j=j+1){}
}

void ALTAVOZ_suena(s32 nota, s32 octava){
	ALTAVOZ_mWriteReg (XPAR_ALTAVOZ_0_S00_AXI_BASEADDR, 0, nota << octava);
}

void ALTAVOZ_calla(){
	ALTAVOZ_mWriteReg (XPAR_ALTAVOZ_0_S00_AXI_BASEADDR, 0, SILENCIO);
}

int generarNumeroAleatorio(int min, int max) {
    if (max < min) {
        int t = min; min = max; max = t;
    }
     rng_seed = (rng_seed << 13) ^ (rng_seed >> 7);
    rng_seed += 0x9e3779b1;
    int rango = max - min + 1;
    int valor = rng_seed;
    if (valor < 0) valor = -valor; // Asegura positivo
    return (valor % rango) + min;
}
void pintarTerreno(){
    xil_printf("Pintando terreno\n");
	u8 i,j;
	int valor;
	for( i =0 ;i< 32 ; i++){
		   valor = (0 << 17) + (i << 12) + 0;
		   putfsl(valor, 0);
		   valor = (31 << 17) + (i << 12) + 0;
		   	   putfsl(valor, 0);
	   }
   for( j =0 ;j< 32 ; j++){
	   valor = (j << 17) + (0 << 12) + 0;
	   putfsl(valor, 0);
	valor = (j << 17) + (31 << 12) + 0;
		   putfsl(valor, 0);
	  }

   for(i=1;i<31;i++){
	   for(j=1;j<31;j++){
		   valor = (j << 17) + (i << 12) + COLOR_GRIS;
		   putfsl(valor, 0);
	   }
   }
}

int coordenadaOcupada(int x, int y) {
    for (int i = 0; i < snake_length; i++) {
        if (snake[i].x == x && snake[i].y == y) return 1;
    }
    return 0;
}

void inicializarJuego() {
    // Inicializar la serpiente
    snake_length = 4;
    snake[0].x = SCREEN_WIDTH / 2;
    snake[0].y = SCREEN_HEIGHT / 2;
    direction = DERECHA;
    dificultad = 100000 ;
    game_over = 0;
    score = 0;
    
    //actualizaScoreLCD(score);
    for(int i = 1; i < snake_length; i++) {
        snake[i].x = snake[0].x - i;
        snake[i].y = snake[0].y;
        xil_printf("Segmento %d: (%d, %d)\n", i, snake[i].x, snake[i].y);
    }

    /* Inicializar semilla determinista (sin time()) */
    rng_seed = 123456789;

    /* Generar la primera manzana en una posicion aleatoria (no sobre la serpiente) */
    int ax, ay;
    xil_printf("Estoy en el bucle de la manzana");
    do {
        ax = generarNumeroAleatorio(1, SCREEN_WIDTH - 1);
        ay = generarNumeroAleatorio(1, SCREEN_HEIGHT - 1);
    } while (coordenadaOcupada(ax, ay));
    appleX = ax;
    appleY = ay;
    //Inicializamos el valor del teclado
    xil_printf("Voy a escribir en el registro del teclado\n");
    TECLADO_MATRIZ_mWriteReg(XPAR_TECLADO_MATRIZ_0_S00_AXI_BASEADDR,0, BASEVALUE);
    xil_printf("Juego inicializado. Escritura en teclado hecha.\n");
}




int compruebaColision() {
    // Comprobar si la serpiente ha chocado consigo misma o con los bordes
    s8 headX = snake[0].x;
    s8 headY = snake[0].y;

    // Comprobar colision con bordes
    if (headX < 2 || headX >= SCREEN_WIDTH || headY < 2 || headY >= SCREEN_HEIGHT) {
        xil_printf("Colision con borde: headX=%d, headY=%d\n", headX, headY);
        return 1; // Colision con borde
    }

    // Comprobar colision consigo misma
    for (int i = 1; i < snake_length; i++) {
        if (snake[i].x == headX && snake[i].y == headY) {
            xil_printf("Colision consigo misma en segmento %d: headX=%d, headY=%d\n", i, headX, headY);
            return 1; // Colision consigo misma
        }
    }

    return 0; // No hay colision
}

void generarNuevaManzana() {
    int x, y;
    do {
        x = generarNumeroAleatorio(1, SCREEN_WIDTH - 1);
        y = generarNumeroAleatorio(1, SCREEN_HEIGHT - 1);
    } while (coordenadaOcupada(x, y));
    appleX = x;
    appleY = y;
}

void agregarSegmentoAlFinal(int x, int y) {
    if (snake_length < MAX_SEGMENTS) {
        snake[snake_length].x = x;
        snake[snake_length].y = y;
        snake_length++;
    }
}


void moverSerpiente() {
    // Guardar la posicion anterior de la cabeza
    if (snake_length <= 0) return;
    int prevTailX = snake[snake_length-1].x;
    int prevTailY = snake[snake_length-1].y;




    /* Mover resto copiando posiciones desde la cabeza hacia la cola */
    for (int i = snake_length - 1; i > 0; i--) {
        snake[i].x = snake[i-1].x;
        snake[i].y = snake[i-1].y;
    }
     // Mover la cabeza en la direccion actual
    switch(direction) {
        case ARRIBA:
        snake[0].y -= 1;
        break;
        case ABAJO:
        snake[0].y += 1;
        break;
        case IZQUIERDA:
        snake[0].x -= 1;
        break;
        case DERECHA:
        snake[0].x += 1;
        break;
    }

    /* Si la cabeza come la manzana */
    if (snake[0].x == appleX && snake[0].y == appleY) {
        score += 1;
        /* Aï¿½adir segmento en la antigua posiciï¿½n de la cola */
        ALTAVOZ_suena(MI,OCTAVA);
        sonido=1;
        agregarSegmentoAlFinal(prevTailX, prevTailY);
        generarNuevaManzana();
        actualizaScoreLCD(score);
        if(snake_length == MAX_SEGMENTS){

        	dificultad=dificultad - dificultad/2;
            if(dificultad < 20000) dificultad = 20000; // Limite minimo de dificultad
            xil_printf("Dificultad aumentada! Dificultad: %d\n", dificultad);
        }
    }
    xil_printf("Serpiente movida a (%d, %d), longitud=%d\n, Manxana en : (%d, %d)", snake[0].x, snake[0].y, snake_length, appleX, appleY);
}

void cambiarDireccion(int direccion) {
    // Cambia la direccion de la serpiente
    switch(direccion) {
        case ARRIBA:
        if (direction != ABAJO) direction = direccion;
        break;
        case ABAJO:
        if (direction != ARRIBA) direction = direccion;
        break;
        case IZQUIERDA:
        if (direction != DERECHA) direction = direccion;
        break;
        case DERECHA:
        if (direction != IZQUIERDA) direction = direccion;
        break;
        default:
        break;
    }
}

void actualizarPantalla() {

    pintarTerreno();
    // Dibujar manzana
    int valor = (appleX << 17) + (appleY << 12) + COLOR_ROJO;
    putfsl(valor, 0);
    // Dibujar serpiente
    for (int i = 0; i < snake_length; i++) {
        valor = (snake[i].x << 17) + (snake[i].y << 12) + COLOR_VERDE;
        putfsl(valor, 0);
    }


}

int teclaPulsada() {
    // Lee registro del teclado
	u32 valor = TECLADO_MATRIZ_mReadReg(XPAR_TECLADO_MATRIZ_0_S00_AXI_BASEADDR, TECLADO_MATRIZ_S00_AXI_SLV_REG0_OFFSET);
    return valor != BASEVALUE;
}


int leerTeclado() {
    u32 valor;
    valor = TECLADO_MATRIZ_mReadReg(XPAR_TECLADO_MATRIZ_0_S00_AXI_BASEADDR, TECLADO_MATRIZ_S00_AXI_SLV_REG0_OFFSET);
    TECLADO_MATRIZ_mWriteReg(XPAR_TECLADO_MATRIZ_0_S00_AXI_BASEADDR, TECLADO_MATRIZ_S00_AXI_SLV_REG0_OFFSET, BASEVALUE);
    rng_seed ^= valor;
    return valor;
}






void setLed(int color) {
    // Escribe registro del valor del led
    if (color == BLUE) {
        // Pone el led en rojo
        LEDS_RGB_mWriteReg(XPAR_LEDS_RGB_0_S00_AXI_BASEADDR, 8, 255); // Azul
    } else {
        // Pone el led en verde
        LEDS_RGB_mWriteReg(XPAR_LEDS_RGB_0_S00_AXI_BASEADDR, 8, 0); // Azul

    }
}

void looseSound(){
	ALTAVOZ_suena(SI, OCTAVA);
	    my_delay(4000); // Retardo aumentado para que sea perceptible [cite: 91]
	    ALTAVOZ_calla();
	    my_delay(1000);  // Silencio breve para separar notas

	    // 2. Bajada de tensión (SOL)
	    ALTAVOZ_suena(SOL, OCTAVA);
	    my_delay(5000);
	    ALTAVOZ_calla();
	    my_delay(1000);

	    // 3. Nota de "error" (FA)
	    ALTAVOZ_suena(FA, OCTAVA);
	    my_delay(6000);
	    ALTAVOZ_calla();
	    my_delay(1000);

	    // 4. Nota final grave y larga (DO)
	    // El DO (0x00000BAA) es la frecuencia más baja disponible
	    ALTAVOZ_suena(DO, OCTAVA);
	    my_delay(15000); // Nota final sostenida

	    ALTAVOZ_calla();
}
// Snake
int main() {

    int jugadorActivo;
    int distancia;

    inicializarJuego();
    pintarTerreno();
    actualizaScoreLCD(0);
    while(1) {
        // Loop infinito
        setLed(GREEN);
        while(!game_over) {
            // Mirar si hay tecla pulsada
            if (teclaPulsada()) {
                // Lee el valor del teclado
                int valor = leerTeclado();

                // Cambia direccion de la serpiente
                switch(valor) {
                    case ARRIBA:
                        cambiarDireccion(ARRIBA);
                        break;
                    case ABAJO:
                        cambiarDireccion(ABAJO);
                        break;
                    case IZQUIERDA:
                        cambiarDireccion(IZQUIERDA);
                        break;
                    case DERECHA:
                        cambiarDireccion(DERECHA);
                        break;
                }

            }

            // Mover serpiente una posicion
            moverSerpiente();
            game_over = compruebaColision();
            // Actualizar pantalla
            actualizarPantalla();
            usleep(dificultad); // Retardo para controlar velocidad del juego
            if(sonido==1){
            	ALTAVOZ_calla();
            	sonido=0;
            }

        }
        setLed(BLUE);
        looseSound();
        // Pedir a jugador si quiere reiniciar
        xil_printf("Juego terminado. Puntuacion: %d. Reiniciar? (s/n)", score);

        // Espera mientras no se pulse una tecla
        while (!teclaPulsada());
        inicializarJuego();
        actualizaScoreLCD(0);

    }

    while(1);
    return 0;
}
