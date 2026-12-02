# PSI-Microcontroladores2-Aula10
Atividade: Comunicação UART

# Projeto UART – Atividade em Duplas (Echo Bot + Async API)

## 1. Informações Gerais

* Dupla:

  * Integrante 1: Cleber Fernandes de Lima  NUSP: 17884589
  * Integrante 2: Yuri Orikassa Simões      NUSP: 17928545

* Objetivo: implementar, testar e documentar aplicações de comunicação UART baseadas nos exemplos oficiais “echo_bot” e “async_api”, utilizando desenvolvimento orientado a testes, diagramas de sequência D2 e registro de evidências.

---

# 2. Estrutura Esperada do Repositório

```
README.md
src/

docs/
  evidence/
  sequence-diagrams/

```

---

# 3. Etapa 1 – Echo Bot (UART Polling/Interrupt)

## 3.1 Descrição do Funcionamento

Descrever aqui de forma textual o comportamento esperado baseado no exemplo oficial.
Link usado como referência:
[https://docs.zephyrproject.org/latest/samples/drivers/uart/echo_bot/README.html](https://docs.zephyrproject.org/latest/samples/drivers/uart/echo_bot/README.html)

## 3.2 Casos de Teste Planejados (TDD)

### CT1 – Eco básico

* Entrada: Palavra Teste
* Saída esperada: Palavra Teste
* Critério de Aceitação: retorno diferenciando letras maiúsculas e minúsculas e com o espaço aparecendo.

**ARQUIVO DE REFERÊNCIA: [EVIDENCIA_CT1](docs/evidence/echo_bot/EVIDENCE_CT1.txt)**

### CT2 – Linha vazia

* Entrada: pressionar Enter sem digitar nenhum caractere.
* Saída esperada: o programa deve identificar o encerramento da linha vazia sem apresentar caracteres indevidos ou duplicar o processamento da mesma entrada.
* Critério de Aceitação: verificar se o programa trata corretamente uma linha sem conteúdo e se não interpreta os caracteres CR e LF como duas entradas independentes.

* Observação: durante os testes, foi observado que a mensagem "Echo: " aparece a cada dois envios. Esse comportamento será investigado para verificar se está relacionado ao tratamento de CR/LF.

**ARQUIVO DE REFERENCIA: [EVIDENCIA_CT2](docs/evidence/echo_bot/EVIDENCE_CT2.txt)**

### CT3 – Linha longa

* Entrada: Isso é uma frase longa que utiliza caractéres especiais e possui a intenção de testar até qual caractére ele reconhece.
* Saída esperada: retorno idêntico
* Critério de Aceitação: retorno diferenciando letras maiúsculas, minúsculas, com o espaço aparecendo. Como opcional, deve-se aparecer os caractéres especiais.

* Observação: o código possui o limite de 30 caractéres legíveis, portanto a frase nunca aparecerá completa

**ARQUIVO DE REFERÊNCIA: [EVIDENCIA_CT3](docs/evidence/echo_bot/EVIDENCE_CT3.txt)**

## 3.3 Implementação

* Arquivo(s) modificados: 
1. Foi modificada a condição de identificação do final de linha na função serial_cb(), separando a detecção dos caracteres CR/LF da verificação de conteúdo do buffer.
2. main.c 
3. prj.conf 
 
* Justificativa das alterações: 
1. Essa alteração evita que caracteres de finalização sejam armazenados como dados quando uma linha vazia é recebida, permitindo que o buffer seja reiniciado corretamente sem gerar mensagens vazias na fila.
2. Foi modificada a questão do limite de caracteres de cada mensagem. Agora, MSG_SIZE terá um valor dinâmico: primeiro o limite será verificado e alterado, caso necessário.
3. Adição da linha "CONFIG_HEAP_MEM_POOL_SIZE=2048".


## 3.4 Evidências de Funcionamento

Salvar evidências em `docs/evidence/echo_bot/`.

Exemplo de referência no README:

```
[Link para o log CT1](docs/evidence/echo_bot/ct1_output.txt)
```

Adicionar aqui pequenos trechos ilustrativos:

```
Hello! I'm your echo bot. Tell me something and press enter:
Echo: Hello World!
```

## 3.5 Diagramas de Sequência D2

Vide material de apoio: https://d2lang.com/tour/sequence-diagrams/

Adicionar arquivos (diagrama completo e o código-base para geração do diagrama) em `docs/sequence-diagrams/`.

---

# 4. Etapa 2 – Async API (Transmissão/Recepção Assíncrona)

## 4.1 Descrição do Funcionamento

Descrever o comportamento esperado de forma textual, especialmente com a alternância TX/RX.
Link usado como referência:
[https://docs.zephyrproject.org/latest/samples/drivers/uart/async_api/README.html](https://docs.zephyrproject.org/latest/samples/drivers/uart/async_api/README.html)

## 4.2 Casos de Teste Planejados (TDD)

### CT1 – Transmissão de pacotes a cada 5s

* Saída esperada: Os pacotes sejam, pelo menos transmitidos
* Observação: o envio dos pacotes aparentemente ocorre 3 vezes somente

### CT2 – Recepção

* Saída esperada: mostrar os pacotes sem erro.
* Observação: o código está retornando o erro -134, de comando não aceito.

### CT3 – Verificação de timing dos 5s

* Saída esperada: todos os pacotes sejam enviados e recebidos na janela de 5 segundos.
* Observação: o código na terceira execução é possível ver um pequeno delay, e apartir dele não ocorre mais nenhuma execução.

**ARQUIVO DE REFERÊNCIA: [EVIDENCIA](docs/evidence/AseyncAPI/EVIDENCE1.txt)**
**UM ÚNICO ARQUIVO POIS TODOS OS ERROS SÃO VISÍVEIS NELES E TODAS EXECUÇÕES GERAM O MESMO TERMINAL**

## 4.3 Implementação

* Arquivos modificados:
* Motivos/Justificativas:

## 4.4 Evidências de Funcionamento

Salvar em `docs/evidence/async_api/`.

Exemplo:

```
Loop 0:
Sending 3 packets (packet size: 5)
Packet: 0
Packet: 1
Packet: 2
```

Ou:

```
RX is now enabled
UART callback: RX_RDY
Data (HEX): 48 65 6C 6C 6F
Data (ASCII): Hello
```

## 4.5 Diagramas de Sequência D2

Vide material de referência: https://d2lang.com/tour/sequence-diagrams/

Adicionar arquivos (diagrama completo e o código-base para geração do diagrama) em `docs/sequence-diagrams/`.

---

# 5. Conclusões da Dupla

* O que deu certo:
* O que foi mais desafiador:
