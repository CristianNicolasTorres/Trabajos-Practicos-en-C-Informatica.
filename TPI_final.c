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
	struct memory *mem = clientp;
	
	char *ptr = realloc(mem->response, mem->size + realsize + 1);
	
	if(ptr == NULL)
		return 0;
	
	mem->response = ptr;
	
	memcpy(&(mem->response[mem->size]), data, realsize);
	
	mem->size += realsize;
	mem->response[mem->size] = '\0';
	
	return realsize;
}

int main(void)
{
	// Leemos el token
	
	FILE *archivo;
	char token[200];
	
	archivo = fopen("token.txt", "r");
	
	if(archivo == NULL)
	{
		printf("Error al abrir el archivo\n");
		return 1;
	}
	
	fgets(token, 200, archivo);
	fclose(archivo);
	
	token[strcspn(token, "\r\n")] = '\0';
	
	// Construimos las URL
	
	char api_url[600];
	char send_url[1000];
	
	int offset = 0;
	
	// Inicializamos CURL
	
	curl_global_init(CURL_GLOBAL_DEFAULT);
	
	CURL *curl = curl_easy_init();
	
	CURLcode res;
	
	struct memory chunk = {NULL, 0};
	
	if(curl)
	{
		while(1)
		{
			// Consultamos getUpdates
			
			sprintf(api_url,
					"https://api.telegram.org/bot%s/getUpdates?offset=%d",
					token, offset);
			
			chunk.response = NULL;
			chunk.size = 0;
			
			curl_easy_setopt(curl, CURLOPT_URL, api_url);
			curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
			curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
			
			res = curl_easy_perform(curl);
			
			if(res == CURLE_OK && chunk.response != NULL)
			{
				printf("\nRespuesta recibida:\n%s\n", chunk.response);
				
				// Buscamos update_id
				
				char *posicion;
				
				posicion = strstr(chunk.response, "\"update_id\"");
				
				if(posicion != NULL)
				{
					posicion = strchr(posicion, ':');
					
					if(posicion != NULL)
					{
						offset = atoi(posicion + 1) + 1;
					}
				}
				
				// Buscamos el mensaje
				
				char *mensaje;
				
				mensaje = strstr(chunk.response, "\"message\":");
				
				if(mensaje != NULL)
				{
					long long chat_id = 0;
					
					char usuario[100] = "";
					char texto[200] = "";
					char respuesta[200] = "";
					
					// Extraemos chat_id
					
					char *chat;
					
					chat = strstr(mensaje, "\"chat\":");
					
					if(chat != NULL)
					{
						char *id;
						
						id = strstr(chat, "\"id\":");
						
						if(id != NULL)
						{
							id = strchr(id, ':');
							
							if(id != NULL)
							{
								chat_id = atoll(id + 1);
							}
						}
						
						// Extraemos first_name
						
						char *nombre;
						
						nombre = strstr(chat, "\"first_name\":");
						
						if(nombre != NULL)
						{
							nombre = strchr(nombre, ':');
							
							if(nombre != NULL)
							{
								nombre = strchr(nombre, '"');
								
								if(nombre != NULL)
								{
									nombre++;
									
									int i = 0;
									
									while(nombre[i] != '"' && i < 99)
									{
										usuario[i] = nombre[i];
										i++;
									}
									
									usuario[i] = '\0';
								}
							}
						}
					}
					
					// Extraemos el texto
					
					char *texto_mensaje;
					
					texto_mensaje = strstr(mensaje, "\"text\":");
					
					if(texto_mensaje != NULL)
					{
						texto_mensaje = strchr(texto_mensaje, ':');
						
						if(texto_mensaje != NULL)
						{
							texto_mensaje = strchr(texto_mensaje, '"');
							
							if(texto_mensaje != NULL)
							{
								texto_mensaje++;
								
								int i = 0;
								
								while(texto_mensaje[i] != '"' && i < 199)
								{
									texto[i] = texto_mensaje[i];
									i++;
								}
								
								texto[i] = '\0';
							}
						}
					}
					
					printf("\nMensaje recibido: %s\n", texto);
					printf("Chat ID obtenido: %lld\n", chat_id);
					
					// Preparamos la respuesta
					
					if(strstr(texto, "hola") != NULL)
					{
						sprintf(respuesta, "Hola, %s", usuario);
					}
					else if(strstr(texto, "chau") != NULL)
					{
						sprintf(respuesta, "Chau, que andes bien");
					}
					
					printf("Respuesta a enviar: %s\n", respuesta);
					
					// Enviamos la respuesta
					
					if(chat_id != 0 && strlen(respuesta) > 0)
					{
						char *texto_codificado;
						
						texto_codificado = curl_easy_escape(curl, respuesta, 0);
						
						if(texto_codificado != NULL)
						{
							sprintf(send_url,
									"https://api.telegram.org/bot%s/sendMessage?chat_id=%lld&text=%s",
									token, chat_id, texto_codificado);
							
							curl_free(texto_codificado);
							
							// Liberamos la respuesta anterior
							
							free(chunk.response);
							chunk.response = NULL;
							chunk.size = 0;
							
							curl_easy_setopt(curl, CURLOPT_URL, send_url);
							
							res = curl_easy_perform(curl);
							
							// Comprobamos el resultado
							
							long codigo_http;
							
							curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &codigo_http);
							
							if(res != CURLE_OK)
							{
								printf("Error CURL: %s\n",
									   curl_easy_strerror(res));
							}
							else
							{
								printf("\nRespuesta de Telegram:\n%s\n",
									   chunk.response ? chunk.response : "Sin respuesta");
								
								if(codigo_http == 200)
								{
									printf("Mensaje enviado correctamente\n");
								}
								else
								{
									printf("Error de Telegram. Codigo HTTP: %ld\n",
										   codigo_http);
								}
							}
						}
					}
				}
			}
			else
			{
				printf("Error al consultar Telegram: %s\n",
					   curl_easy_strerror(res));
			}
			
			// Liberamos memoria
			
			free(chunk.response);
			chunk.response = NULL;
			chunk.size = 0;
			
			sleep(2);
		}
		
		curl_easy_cleanup(curl);
	}
	
	curl_global_cleanup();
	
	return 0;
}
