# Projeto Trem

Este é um projeto desenvolvido em C++ utilizando a biblioteca gráfica Qt5. Ele simula o movimento de trens em trilhos concorrentes, onde ocorre sincronização e controle de concorrência.

## Pré-requisitos (Linux / Ubuntu)

Para compilar o código, é preciso dos pacotes de desenvolvimento do Qt5 e das ferramentas de compilação:

```bash
sudo apt update
sudo apt install build-essential qtbase5-dev qtchooser qt5-qmake qtbase5-dev-tools
```

## Como Compilar

Abra o terminal na pasta do projeto e execute os seguintes comandos:

1. Gere o arquivo `Makefile` a partir do arquivo de projeto do Qt (`Trem.pro`):
   ```bash
   qmake Trem.pro
   ```

2. Compile o código executando o comando `make`:
   ```bash
   make
   ```

## Como Rodar

Após compilar o projeto com sucesso, um arquivo executável chamado `Trem` será criado. Para rodá-lo, execute:

```bash
./Trem
```
