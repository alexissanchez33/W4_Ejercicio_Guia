#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdio.h>
#include <pthread.h>

int contador;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

int i;
int sockets[100];

// --- Funciones de conversión ---
float fahrenheit_a_celsius(float f) {
	return (f - 32) * 5.0 / 9.0;
}

float celsius_a_fahrenheit(float c) {
	return (c * 9.0 / 5.0) + 32;
}

// --- Hilo por cliente ---
void *AtenderCliente(void *socket)
{
	int sock_conn;
	int *s;
	s = (int *) socket;
	sock_conn = *s;
	
	char peticion[512];
	char respuesta[512];
	int ret;
	int terminar = 0;
	
	while (terminar == 0)
	{
		ret = read(sock_conn, peticion, sizeof(peticion));
		if (ret <= 0) break;
		peticion[ret] = '\0';
		printf("Peticion: %s\n", peticion);
		
		char *p = strtok(peticion, "/");
		int codigo = atoi(p);
		int numForm;
		float valor, resultado;
		
		if (codigo == 0) {
			terminar = 1;
		}
		else {
			p = strtok(NULL, "/");
			numForm = atoi(p);
			p = strtok(NULL, "/");
			valor = atof(p);
			
			if (codigo == 1) { // Fahrenheit a Celsius
				resultado = fahrenheit_a_celsius(valor);
				sprintf(respuesta, "1/%d/%.2f", numForm, resultado);
			}
			else if (codigo == 2) { // Celsius a Fahrenheit
				resultado = celsius_a_fahrenheit(valor);
				sprintf(respuesta, "2/%d/%.2f", numForm, resultado);
			}
			else {
				sprintf(respuesta, "%d/%d/ERROR", codigo, numForm);
			}
			
			printf("Respuesta: %s\n", respuesta);
			write(sock_conn, respuesta, strlen(respuesta));
		}
	}
	
	close(sock_conn);
	return NULL;
}

// --- Servidor principal ---
int main(int argc, char *argv[])
{
	int sock_conn, sock_listen;
	struct sockaddr_in serv_adr;
	
	if ((sock_listen = socket(AF_INET, SOCK_STREAM, 0)) < 0)
	{
		printf("Error creando socket\n");
		return 1;
	}
	
	memset(&serv_adr, 0, sizeof(serv_adr));
	serv_adr.sin_family = AF_INET;
	serv_adr.sin_addr.s_addr = htonl(INADDR_ANY);
	serv_adr.sin_port = htons(9080);
	
	if (bind(sock_listen, (struct sockaddr *)&serv_adr, sizeof(serv_adr)) < 0)
	{
		printf("Error en bind\n");
		return 1;
	}
	
	if (listen(sock_listen, 5) < 0)
	{
		printf("Error en listen\n");
		return 1;
	}
	
	printf("Servidor de conversiones F↔C escuchando en puerto 9080...\n");
	
	pthread_t thread;
	i = 0;
	
	for (;;)
	{
		sock_conn = accept(sock_listen, NULL, NULL);
		printf("He recibido conexion\n");
		
		sockets[i] = sock_conn;
		pthread_create(&thread, NULL, AtenderCliente, &sockets[i]);
		i++;
	}
	
	close(sock_listen);
	return 0;
}
