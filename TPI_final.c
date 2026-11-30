// https://github.com/CristianNicolasTorres/BMI-Calculator-in-C/blob/main/TPI_final.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>

struct memory {
	char *response;
	size_t size;
};

static size_t cb(char *data, size_t size, size_t nmemb, void *clientp)
{
	size_t realsize = size * nmemb;
	struct memory *mem = (struct memory *)clientp;
	
	char *ptr = realloc(mem->response, mem->size + realsize + 1);
	if(!ptr) return 0;
	
	mem->response = ptr;
	memcpy(&(mem->response[mem->size]), data, realsize);
	mem->size += realsize;
	mem->response[mem->size] = 0;
	
	return realsize;
}

void guardar_log(char *nombre, char *texto)
{
	FILE *f = fopen("bot_log.txt", "a");
	if (f != NULL) {
		fprintf(f, "Usuario: %s | Mensaje: %s\n", nombre, texto);
		fclose(f);
	}
}

void enviar_mensaje(char *token, long chat_id, char *texto)
{
	CURL *curl;
	char msg_fix[512];
	char url_send[512];
	int i, j = 0;
	
	for (i = 0; texto[i] != '\0' && j < 480; i++) {
		if (texto[i] == ' ') {
			msg_fix[j++] = '%';
			msg_fix[j++] = '2';
			msg_fix[j++] = '0';
		} else {
			msg_fix[j++] = texto[i];
		}
	}
	msg_fix[j] = '\0';
	
	sprintf(url_send, "https://api." "telegram.org/bot%s/sendMessage?chat_id=%ld&text=%s", token, chat_id, msg_fix);
	
	curl = curl_easy_init();
	if (curl) {
		curl_easy_setopt(curl, CURLOPT_URL, url_send);
		curl_easy_perform(curl);
		curl_easy_cleanup(curl);
	}
}

int main(int argc, char *argv[])
{
	char token[256];
	char api_url[512];
	FILE *f;
	long last_update_id = 0;
	
	if (argc < 2) {
		printf("Error: Falta pasar archivo token.txt\n");
		return 1;
	}
	
	f = fopen(argv[1], "r");
	if (f == NULL) {
		printf("Error al abrir archivo de token\n");
		return 1;
	}
	
	fscanf(f, "%s", token);
	fclose(f);
	
	printf("Token cargado: %s\n", token);
	printf("Bot iniciado y escuchando mensajes...\n\n");
	
	while (1) {
		CURL *curl;
		struct memory chunk = {0};
		
		if (last_update_id == 0) {
			sprintf(api_url, "https://api." "telegram.org/bot%s/getUpdates", token);
		} else {
			sprintf(api_url, "https://api." "telegram.org/bot%s/getUpdates?offset=%ld", token, last_update_id + 1);
		}
		
		curl = curl_easy_init();
		if (curl) {
			curl_easy_setopt(curl, CURLOPT_URL, api_url);
			curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
			curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
			
			if (curl_easy_perform(curl) == 0 && chunk.response != NULL) {
				char *p_upd = strstr(chunk.response, "\"update_id\":");
				
				if (p_upd != NULL) {
					long upd_id = 0;
					long chat_id = 0;
					char nombre[100] = "Usuario";
					char texto[256] = "";
					
					sscanf(p_upd, "\"update_id\":%ld", &upd_id);
					if (upd_id > 0) {
						last_update_id = upd_id;
					}
					
					char *p_chat = strstr(chunk.response, "\"chat\":");
					if (p_chat != NULL) {
						char *p_id = strstr(p_chat, "\"id\":");
						if (p_id != NULL) {
							sscanf(p_id, "\"id\":%ld", &chat_id);
						}
					}
					
					char *p_name = strstr(chunk.response, "\"first_name\":\"");
					if (p_name != NULL) {
						sscanf(p_name, "\"first_name\":\"%99[^\"]\"", nombre);
					}
					
					char *p_text = strstr(chunk.response, "\"text\":\"");
					if (p_text != NULL) {
						sscanf(p_text, "\"text\":\"%255[^\"]\"", texto);
					}
					
					printf("Mensaje recibido de %s: %s\n", nombre, texto);
					
					guardar_log(nombre, texto);
					
					if (strstr(texto, "hola") != NULL || strstr(texto, "Hola") != NULL) {
						char resp[256];
						sprintf(resp, "Hola, %s", nombre);
						enviar_mensaje(token, chat_id, resp);
						guardar_log("BOT", resp);
						printf("Bot respondio: %s\n", resp);
					} else if (strstr(texto, "chau") != NULL || strstr(texto, "Chau") != NULL) {
						char resp[256] = "Chau! Que tengas buen dia";
						enviar_mensaje(token, chat_id, resp);
						guardar_log("BOT", resp);
						printf("Bot respondio: %s\n", resp);
					}
				}
				
				free(chunk.response);
			}
			curl_easy_cleanup(curl);
		}
		
		sleep(2);
	}
	
	return 0;
}
