CC=gcc
OPZIONI=-Wall -g
NOME_SERVER = server
OBJ_SERVER = objs/server.o objs/utils_server.o objs/servizi.o objs/utils_servizi.o
NOME_CLIENT = client
OBJ_CLIENT = objs/client.o objs/utils_client.o

all: $(NOME_SERVER) $(NOME_CLIENT)

$(NOME_SERVER): $(OBJ_SERVER)
	$(CC) $(OPZIONI) -o $@ $^

$(NOME_CLIENT): $(OBJ_CLIENT)
	$(CC) $(OPZIONI) -o $@ $^

objs/%.o:%.c
	mkdir -p objs
	$(CC) $(OPZIONI) -o $@ -c $<

clean:
	rm -rf objs/*.o

.PHONY: all clean