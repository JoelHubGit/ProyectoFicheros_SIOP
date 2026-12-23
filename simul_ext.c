#include<stdio.h>
#include<string.h>
#include<ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
              char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
              char *nombreantiguo, char *nombrenuevo);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
             EXT_DATOS *memdatos, char *nombre);
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre,  FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

int main()
{
	 char comando[LONGITUD_COMANDO];
	 char orden[LONGITUD_COMANDO];
	 char argumento1[LONGITUD_COMANDO];
	 char argumento2[LONGITUD_COMANDO];
	 
     EXT_SIMPLE_SUPERBLOCK ext_superblock;
     EXT_BYTE_MAPS ext_bytemaps;
     EXT_BLQ_INODOS ext_blq_inodos;
     EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
     EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
     EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
     int grabardatos = 0;
     FILE *fent;
     
     // Lectura del fichero completo de una sola vez
     fent = fopen("particion.bin","r+b");
     if (fent == NULL) {
         printf("ERROR: no se ha podido abrir particion.bin\n");
         return 1;
     }
     if (fread(&datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent) != MAX_BLOQUES_PARTICION) {
         printf("ERROR: particion.bin no tiene el tamano esperado\n");
         fclose(fent);
         return 1;
     }   
     
     
    memcpy(&ext_superblock,(EXT_SIMPLE_SUPERBLOCK *)&datosfich[0], SIZE_BLOQUE);
    memcpy(&directorio,(EXT_ENTRADA_DIR *)&datosfich[3], sizeof(directorio));
    memcpy(&ext_bytemaps,(EXT_BLQ_INODOS *)&datosfich[1], SIZE_BLOQUE);
    memcpy(&ext_blq_inodos,(EXT_BLQ_INODOS *)&datosfich[2], SIZE_BLOQUE);
    memcpy(&memdatos,(EXT_DATOS *)&datosfich[4],MAX_BLOQUES_DATOS*SIZE_BLOQUE);
     
     // Bucle de tratamiento de comandos
    for (;;){
		do {
		    printf (">> ");
		    fflush(stdout);
		    fgets(comando, LONGITUD_COMANDO, stdin);
		} while (ComprobarComando(comando,orden,argumento1,argumento2) !=0);

	    if (strcmp(orden,"dir")==0) {
            Directorio(directorio,&ext_blq_inodos);
            continue;
        } 

        else if (strcmp(orden,"info")==0) {
            LeeSuperBloque(&ext_superblock);
            continue;
        }
        else if (strcmp(orden,"bytemaps")==0) {
            Printbytemaps(&ext_bytemaps);
            continue;
        }

        else if (strcmp(orden,"imprimir")==0) {
            if (argumento1[0] == '\0') {
                printf("ERROR: uso: imprimir <nombre_fichero>\n");
                continue;
            }
            Imprimir(directorio, &ext_blq_inodos, memdatos, argumento1);
            continue;
        }

        else if (strcmp(orden,"rename")==0) {
            if (argumento1[0] == '\0' || argumento2[0] == '\0') {
                printf("ERROR: uso: rename <nombre_actual> <nombre_nuevo>\n");
                continue;
            }
            // Si hay error no se modifica nada y no hace falta grabar
            if (Renombrar(directorio, &ext_blq_inodos, argumento1, argumento2) != 0){
                continue;
            }
        }

        else if (strcmp(orden,"remove")==0) {
            if (argumento1[0] == '\0') {
                printf("ERROR: uso: remove <nombre_fichero>\n");
                continue;
            }
            if (Borrar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, argumento1, fent) != 0){
                continue;
            } 
        }

        else if (strcmp(orden,"copy")==0) {
            if (argumento1[0] == '\0' || argumento2[0] == '\0') {
                printf("ERROR: uso: copy <fichero_origen> <fichero_destino>\n");
                continue;
            }
            if (Copiar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, memdatos, argumento1, argumento2, fent) != 0) {
                continue;
            }
            //copy modifica bloques de datos asi que hay que grabarlos tambien
            grabardatos = 1;
        }

         // Si no es ninguno de los anteriores ni "salir", el comando no existe
        else if (strcmp(orden,"salir")!=0) {
            printf("ERROR: Comando erroneo [bytemaps,copy,dir,info,imprimir,rename,remove,salir]\n");
            continue;
        }
         // Escritura de metadatos en comandos rename, remove, copy     
        Grabarinodosydirectorio(directorio,&ext_blq_inodos,fent);
        GrabarByteMaps(&ext_bytemaps,fent);
        GrabarSuperBloque(&ext_superblock,fent);

        if (grabardatos){
            GrabarDatos(memdatos,fent);
        } 
        grabardatos = 0;
         //Si el comando es salir se habran escrito todos los metadatos
        if (strcmp(orden,"salir")==0){
            GrabarDatos(memdatos,fent);
            fclose(fent);
            return 0;
        }
    }
}


//Separa la linea escrita en la orden y hasta 2 argumentos
//Ej: "rename HOLA.txt ADIOS.txt" -> orden="rename", arg1="HOLA.txt", arg2="ADIOS.txt"
//Devuelve 1 si la linea esta vacia y 0 si no
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2)
{
    int leidos;

    orden[0] = '\0';
    argumento1[0] = '\0';
    argumento2[0] = '\0';

    leidos = sscanf(strcomando, "%99s %99s %99s", orden, argumento1, argumento2);

    if (leidos < 1){
        return 1;
    }
        
    return 0;
}

//Comando info: muestra la informacion del superbloque
//Tamano de bloque, inodos y bloques totales y libres y primer bloque de datos
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup){
    printf("Bloque %u Bytes\n", psup->s_block_size);
    printf("inodos particion = %u\n", psup->s_inodes_count);
    printf("inodos libres = %u\n", psup->s_free_inodes_count);
    printf("Bloques particion = %u\n", psup->s_blocks_count);
    printf("Bloques libres = %u\n", psup->s_free_blocks_count);
    printf("Primer bloque de datos = %u\n", psup->s_first_data_block);
}

//Comando bytemaps: muestra el bytemap de inodos entero y los 25 primeros bloques
//1 = ocupado, 0 = libre
void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps)
{
    int i;

    printf("Inodos :");
    for (i = 0; i < MAX_INODOS; i++) {
        printf("%d ", ext_bytemaps->bmap_inodos[i]);
    }

    printf("\nBloques [0-25] :");
    for (i = 0; i < 25; i++) {
        printf("%d ", ext_bytemaps->bmap_bloques[i]);
    }
    printf("\n");
}

//Comando dir: muestra cada fichero con su tamano, inodo y bloques
//Se salta las entradas vacias y la entrada "."
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos){
    int i, j;
    EXT_SIMPLE_INODE *inodo;

    for (i = 0; i < MAX_FICHEROS; i++) {
        // Saltamos las entradas vacias y la del directorio raiz "."
        if (directorio[i].dir_inodo == NULL_INODO)
            continue;
        if (strcmp(directorio[i].dir_nfich, ".") == 0)
            continue;

        // Con el numero de inodo vamos a la lista de inodos
        inodo = &inodos->blq_inodos[directorio[i].dir_inodo];

        printf("%s\ttamano:%u\tinodo:%d bloques:",
               directorio[i].dir_nfich,
               inodo->size_fichero,
               directorio[i].dir_inodo);

        // Mostramos los bloques hasta encontrar uno vacio
        for (j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
            if (inodo->i_nbloque[j] == NULL_BLOQUE)
                break;
            printf(" %d", inodo->i_nbloque[j]);
        }
        printf("\n");
    }
}

//Busca un fichero por su nombre en el directorio
//Devuelve su posicion en el directorio o -1 si no existe
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre)
{
    int i;

    for (i = 0; i < MAX_FICHEROS; i++) {
        if (directorio[i].dir_inodo == NULL_INODO)
            continue;
        if (strcmp(directorio[i].dir_nfich, ".") == 0)
            continue;
        if (strcmp(directorio[i].dir_nfich, nombre) == 0)
            return i;
    }
    return -1;
}

//Comando rename: cambia el nombre de un fichero en el directorio
//Comprueba que existe y que el nombre nuevo no esta en uso
//Devuelve 0 si va bien y -1 si hay error
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombreantiguo, char *nombrenuevo)
{
    int pos;

    pos = BuscaFich(directorio, inodos, nombreantiguo);
    if (pos == -1) {
        printf("ERROR: el fichero %s no existe\n", nombreantiguo);
        return -1;
    }
    if (BuscaFich(directorio, inodos, nombrenuevo) != -1) {
        printf("ERROR: el fichero %s ya existe\n", nombrenuevo);
        return -1;
    }
    if (strlen(nombrenuevo) >= LEN_NFICH) {
        printf("ERROR: el nombre %s es demasiado largo (maximo %d caracteres)\n", nombrenuevo, LEN_NFICH - 1);
        return -1;
    }

    strcpy(directorio[pos].dir_nfich, nombrenuevo);
    return 0;
}

//Comando imprimir: junta los bloques del fichero en orden y muestra el texto
//Devuelve 0 si va bien y -1 si el fichero no existe
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre)
{
    char texto[MAX_NUMS_BLOQUE_INODO * SIZE_BLOQUE + 1];
    EXT_SIMPLE_INODE *inodo;
    int pos, j;
    unsigned short int bloque;

    pos = BuscaFich(directorio, inodos, nombre);
    if (pos == -1) {
        printf("ERROR: el fichero %s no existe\n", nombre);
        return -1;
    }

    inodo = &inodos->blq_inodos[directorio[pos].dir_inodo];

    // Copiamos los bloques en el orden en que aparecen en el inodo
    for (j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
        bloque = inodo->i_nbloque[j];
        if (bloque == NULL_BLOQUE){
            break;
        }
        memcpy(&texto[j * SIZE_BLOQUE], memdatos[bloque - PRIM_BLOQUE_DATOS].dato, SIZE_BLOQUE);
    }

    texto[inodo->size_fichero] = '\0';
    puts(texto);
    return 0;
}

//Comando remove: libera el inodo, los bloques y la entrada del directorio
//Los datos de los bloques no se borran
//Devuelve 0 si va bien y -1 si el fichero no existe
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre, FILE *fich)
{
    int pos, j;
    unsigned short int ninodo, bloque;
    EXT_SIMPLE_INODE *inodo;

    pos = BuscaFich(directorio, inodos, nombre);
    if (pos == -1) {
        printf("ERROR: el fichero %s no existe\n", nombre);
        return -1;
    }

    // Guardamos el numero de inodo antes de vaciar la entrada del directorio
    ninodo = directorio[pos].dir_inodo;
    inodo = &inodos->blq_inodos[ninodo];

    // liberamos los bloques
    for (j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
        bloque = inodo->i_nbloque[j];

        if (bloque != NULL_BLOQUE) {
            ext_bytemaps->bmap_bloques[bloque] = 0;
            ext_superblock->s_free_blocks_count++;
        }

        inodo->i_nbloque[j] = NULL_BLOQUE;
    }

    // liberamos el inodo
    inodo->size_fichero = 0;
    ext_bytemaps->bmap_inodos[ninodo] = 0;
    ext_superblock->s_free_inodes_count++;

    // borramos la entrada del directorio
    strcpy(directorio[pos].dir_nfich, "");
    directorio[pos].dir_inodo = NULL_INODO;

    return 0;
}

//Comando copy: copia un fichero en otro nuevo
//Busca un hueco en el directorio, un inodo y bloques libres y copia los datos
//Devuelve 0 si va bien y -1 si hay error
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino, FILE *fich)
{
    int posorigen, posdestino, j;
    int ninodo, nbloques;
    unsigned short int bloqueorigen, bloquedestino;
    EXT_SIMPLE_INODE *inodoorigen, *inododestino;

    // comprobamos los nombres
    posorigen = BuscaFich(directorio, inodos, nombreorigen);
    if (posorigen == -1) {
        printf("ERROR: el fichero %s no existe\n", nombreorigen);
        return -1;
    }
    if (BuscaFich(directorio, inodos, nombredestino) != -1) {
        printf("ERROR: el fichero %s ya existe\n", nombredestino);
        return -1;
    }
    if (strlen(nombredestino) >= LEN_NFICH) {
        printf("ERROR: el nombre %s es demasiado largo (maximo %d caracteres)\n",
               nombredestino, LEN_NFICH - 1);
        return -1;
    }

    // buscamos un hueco en el directorio
    posdestino = -1;
    for (j = 0; j < MAX_FICHEROS; j++) {
        if (directorio[j].dir_inodo == NULL_INODO) {
            posdestino = j;
            break;
        }
    }
    if (posdestino == -1) {
        printf("ERROR: el directorio esta lleno\n");
        return -1;
    }

    // buscamos un inodo libre
    ninodo = -1;
    for (j = 0; j < MAX_INODOS; j++) {
        if (ext_bytemaps->bmap_inodos[j] == 0) {
            ninodo = j;
            break;
        }
    }
    if (ninodo == -1) {
        printf("ERROR: no quedan inodos libres\n");
        return -1;
    }

    // miramos si hay bloques libres suficientes
    inodoorigen = &inodos->blq_inodos[directorio[posorigen].dir_inodo];
    nbloques = 0;
    for (j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
        if (inodoorigen->i_nbloque[j] != NULL_BLOQUE)
            nbloques++;
    }
    if (ext_superblock->s_free_blocks_count < (unsigned int) nbloques) {
        printf("ERROR: no quedan bloques libres suficientes\n");
        return -1;
    }

    // ocupamos el inodo nuevo
    inododestino = &inodos->blq_inodos[ninodo];
    ext_bytemaps->bmap_inodos[ninodo] = 1;
    ext_superblock->s_free_inodes_count--;
    inododestino->size_fichero = inodoorigen->size_fichero;
    for (j = 0; j < MAX_NUMS_BLOQUE_INODO; j++)
        inododestino->i_nbloque[j] = NULL_BLOQUE;

    // copiamos los bloques uno a uno
    for (j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
        bloqueorigen = inodoorigen->i_nbloque[j];
        if (bloqueorigen == NULL_BLOQUE)
            break;

        // Primer bloque libre de la zona de datos
        bloquedestino = PRIM_BLOQUE_DATOS;
        while (ext_bytemaps->bmap_bloques[bloquedestino] != 0)
            bloquedestino++;

        ext_bytemaps->bmap_bloques[bloquedestino] = 1;
        ext_superblock->s_free_blocks_count--;
        inododestino->i_nbloque[j] = bloquedestino;

        // restamos 4 porque memdatos empieza en el bloque 4
        memcpy(memdatos[bloquedestino - PRIM_BLOQUE_DATOS].dato,
               memdatos[bloqueorigen - PRIM_BLOQUE_DATOS].dato,
               SIZE_BLOQUE);
    }

    // añadimos el fichero al directorio
    strcpy(directorio[posdestino].dir_nfich, nombredestino);
    directorio[posdestino].dir_inodo = ninodo;

    return 0;
}

//Funciones para grabar en particion.bin lo que hay en memoria
//Graba los inodos (bloque 2) y el directorio (bloque 3)
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich)
{
    fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET);
    fwrite(inodos, SIZE_BLOQUE, 1, fich);

    // el directorio ocupa 400 bytes, no 512
    fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET);
    fwrite(directorio, sizeof(EXT_ENTRADA_DIR), MAX_FICHEROS, fich);
}

//Graba los bytemaps (bloque 1)
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich)
{
    fseek(fich, 1 * SIZE_BLOQUE, SEEK_SET);
    fwrite(ext_bytemaps, SIZE_BLOQUE, 1, fich);
}

//Graba el superbloque (bloque 0)
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich)
{
    fseek(fich, 0, SEEK_SET);
    fwrite(ext_superblock, SIZE_BLOQUE, 1, fich);
}

//Graba los 96 bloques de datos (bloques 4 a 99)
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich)
{
    fseek(fich, PRIM_BLOQUE_DATOS * SIZE_BLOQUE, SEEK_SET);
    fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich);
}