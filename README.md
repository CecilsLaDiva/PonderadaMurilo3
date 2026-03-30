# PonderadaMuriloWokWi

Referência Atividade 1: [https://github.com/CecilsLaDiva/PonderadaBackInfraMurilo]

# Instruções

## Instrucoes (passo a passo)

### 1) Subir o backend da Atividade 1

No repositorio da Atividade 1:

```bash
docker compose up --build -d
```

Validar saude da API:

```bash
curl http://localhost:8080/health
```

### 2) Descobrir o IP local da maquina

No Windows:

```powershell
ipconfig
```

Pegar o IPv4 da interface de rede (exemplo: `192.168.15.100`).

### 3) Configurar firmware do Pico W

No arquivo `firmware/pico_w_telemetria.ino`, ajustar:
- `WIFI_SSID` e `WIFI_PASSWORD` (no Wokwi, normalmente `Wokwi-GUEST` sem senha)
- `BACKEND_URL` para `http://<SEU_IP_LOCAL>:8080/telemetria`

Exemplo:

```cpp
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* BACKEND_URL = "http://192.168.15.100:8080/telemetria";
```

### 4) Rodar a simulacao no Wokwi

- Abrir projeto no Wokwi
- Confirmar `diagram.json`
- Rodar a simulacao
- Abrir Serial Monitor

No serial, verificar:
- leitura analogica (`[ANALOG] media=... V`)
- leitura digital com debounce (`[DIGITAL] estado estavel mudou...`)

# Explicações

Este arquivo e a documentacao da minha entrega da Atividade 2.

Segui o caminho 1 e realizei ela sem o Raspberry Pi físico.

Mantive o backend da Atividade 1 e fiz a parte embarcada com **Raspberry Pi Pico W simulado no Wokwi** (sem dispositivo fisico), usando **Arduino Framework**.

Objetivo da entrega:
- ler sensor digital e analogico no Pico W;
- conectar no Wi-Fi;
- enviar telemetria para o endpoint `POST /telemetria` da Atividade 1;
- ter retry/fila local para lidar com falhas de conectividade.

## Contexto e link da Atividade 1

Backend base reutilizado nesta atividade:
- Repositorio da Atividade 1: `PonderadaBackInfraMurilo-main`
- Endpoint usado: `POST /telemetria`
- Payload esperado:

```json
{
  "id_dispositivo": "disp-001",
  "instante": "2026-03-22T12:00:00Z",
  "tipo_sensor": "temperatura",
  "natureza_leitura": "analogico",
  "valor_coletado": "25.3"
}
```

## Framework e ambiente usados

- **Framework:** Arduino Framework (core para Raspberry Pi Pico W)
- **Simulacao:** Wokwi
- **Backend alvo:** API Go da Atividade 1 rodando localmente em `http://<ip-local>:8080`

## Sensores integrados e pinos

Usei dois sensores no Wokwi:

1. **Sensor digital (botao)**
   - pino GPIO: `GP15`
   - modo: `INPUT_PULLUP`
   - natureza enviada: `discreto`
   - valores enviados: `"1"` (pressionado) e `"0"` (solto)
   - tratamento: debounce por software

2. **Sensor analogico (potenciometro)**
   - pino ADC: `GP26` (ADC0)
   - natureza enviada: `analogico`
   - faixa esperada: `0.000 V` ate `3.300 V`
   - tratamento: media movel para suavizacao de ruido

## Diagrama de conexao (Wokwi)

Conexoes usadas:
- potenciometro `VCC -> 3V3`, `GND -> GND`, `SIG -> GP26`
- botao `1.l -> GP15`, `2.l -> GND`

# Comprovações

## Backend

Abaixo encontramos o resultado do processo de levantar o backend com o dockercompose:

```
PS C:\Usedocker compose up --build -ditLab\PonderadaBackInfraMurilo-main>        
#1 [internal] load local bake definitions
#1 reading from stdin 1.25kB 0.0s done
#1 DONE 0.0s

#2 [backend internal] load build definition from Dockerfile
#2 transferring dockerfile: 341B 0.0s done
#2 DONE 0.0s

#3 [consumer internal] load build definition from Dockerfile
#3 transferring dockerfile: 360B 0.0s done
#3 DONE 0.1s

#4 [consumer internal] load metadata for docker.io/library/alpine:3.20
#4 ...

#5 [auth] library/golang:pull token for registry-1.docker.io
#5 DONE 0.0s

#6 [auth] library/alpine:pull token for registry-1.docker.io
#6 DONE 0.0s

#7 [consumer internal] load metadata for docker.io/library/golang:1.22-alpine
#7 ...

#4 [consumer internal] load metadata for docker.io/library/alpine:3.20
#4 DONE 1.3s

#7 [consumer internal] load metadata for docker.io/library/golang:1.22-alpine
#7 DONE 1.6s

#8 [consumer internal] load .dockerignore
#8 transferring context: 2B 0.0s done
#8 DONE 0.0s

#9 [backend internal] load .dockerignore
#9 transferring context: 2B done
#9 DONE 0.0s

#10 [consumer internal] load build context
#10 DONE 0.0s

#11 [backend internal] load build context
#11 DONE 0.0s

#12 [backend stage-1 1/3] FROM docker.io/library/alpine:3.20@sha256:a4f4213abb84c497377b8544c81b3564f313746700372ec4fe84653e4fb03805
#12 resolve docker.io/library/alpine:3.20@sha256:a4f4213abb84c497377b8544c81b3564f313746700372ec4fe84653e4fb03805 0.0s done
#12 DONE 0.0s

#13 [consumer build 1/6] FROM docker.io/library/golang:1.22-alpine@sha256:1699c10032ca2582ec89a24a1312d986a3f094aed3d5c1147b19880afe40e052
#13 resolve docker.io/library/golang:1.22-alpine@sha256:1699c10032ca2582ec89a24a1312d986a3f094aed3d5c1147b19880afe40e052 0.0s done
#13 resolve docker.io/library/golang:1.22-alpine@sha256:1699c10032ca2582ec89a24a1312d986a3f094aed3d5c1147b19880afe40e052 0.0s done
#13 DONE 0.1s

#11 [backend internal] load build context
#11 transferring context: 485B 0.0s done
#11 DONE 0.0s

#10 [consumer internal] load build context
#10 transferring context: 414B done
#10 DONE 0.0s

#14 [backend build 6/6] RUN CGO_ENABLED=0 GOOS=linux GOARCH=amd64 go build -o /api-telemetria ./cmd/api
#14 CACHED

#15 [backend build 4/6] RUN go mod download
#15 CACHED

#16 [backend build 3/6] COPY go.mod ./
#16 CACHED

#17 [backend build 5/6] COPY . .
#17 CACHED

#18 [backend stage-1 3/3] COPY --from=build /api-telemetria /usr/local/bin/api-telemetria
#18 CACHED

#19 [consumer build 4/6] RUN go mod download
#19 CACHED

#20 [consumer build 3/6] COPY go.mod ./
#20 CACHED

#21 [consumer build 6/6] RUN CGO_ENABLED=0 GOOS=linux GOARCH=amd64 go build -o /consumidor-telemetria ./cmd/worker
#21 CACHED

#22 [consumer build 5/6] COPY . .
#22 CACHED

#23 [consumer stage-1 2/3] WORKDIR /app
#23 CACHED

#24 [consumer build 2/6] WORKDIR /app
#24 CACHED

#25 [consumer stage-1 3/3] COPY --from=build /consumidor-telemetria /usr/local/bin/consumidor-telemetria
#25 CACHED

#26 [consumer] exporting to image
#26 exporting layers done
#26 exporting manifest sha256:280aee12a6d8b316274a2adfb7a8c1a9acdc3785cbfaf740b263557eb77cdf8a done
#26 exporting config sha256:dfa582d1bc61a407da97171385bd12c196c20a239e48c8eab2a6e8749c2da6ad done
#26 exporting attestation manifest sha256:f0457a20b2511e287c17f1c4526fac8d1a631e28aa076be8e931f163ca3f5a73
#26 exporting attestation manifest sha256:f0457a20b2511e287c17f1c4526fac8d1a631e28aa076be8e931f163ca3f5a73 0.1s done
#26 exporting manifest list sha256:774f62553be46b032b2d9ec3b817bf9c7c4ded3800e7fb6a2380ab21cbd436b0
#26 exporting manifest list sha256:774f62553be46b032b2d9ec3b817bf9c7c4ded3800e7fb6a2380ab21cbd436b0 0.0s done
#26 naming to docker.io/library/ponderadabackinframurilo-main-consumer:latest done
#26 unpacking to docker.io/library/ponderadabackinframurilo-main-consumer:latest 0.0s done
#26 DONE 0.2s

#27 [backend] exporting to image
#27 exporting layers done
#27 exporting manifest sha256:09559bfc39fb8cbfee8e36a36b6672107e4af12fe8290f811161655c8b13d39d done
#27 exporting config sha256:ad584bfb927c19fad1c25b4288a5eb3cc412aa9e39b38f3ec3bb0aed0138565c done
#27 exporting attestation manifest sha256:f46429712facc0c69dadf96780ade27ec077b9dcedeb5abd7303643a5a2ca4c0 0.1s done
#27 exporting manifest list sha256:3f6d9ffaeed1a63212e144d4615b34d10ec31515bea8db22230157ac6629f856 0.0s done
#27 naming to docker.io/library/ponderadabackinframurilo-main-backend:latest 0.0s done
#27 unpacking to docker.io/library/ponderadabackinframurilo-main-backend:latest 0.0s done
#27 DONE 0.2s

#28 [backend] resolving provenance for metadata file
#28 DONE 0.0s

#29 [consumer] resolving provenance for metadata file
#29 DONE 0.0s
[+] up 6/6
 ✔ Image ponderadabackinframurilo-main-backend  Built            2.9s
 ✔ Image ponderadabackinframurilo-main-consumer Built            2.9s
 ✔ Container fila-rabbitmq                      Healthy            1.4s
 ✔ Container banco-postgres                     Healthy            1.4s
 ✔ Container consumidor-telemetria              Started            1.7s
 ✔ Container backend-telemetria                 Started            1.7s
  1.7s
 ✔ Container backend-telemetria                 Started                      1.7s
tLab\PonderadaBackInfraMurilo-main>
PS C:\Users\CeciliaCoelho\Documents\GitLab\PonderadaBackInfraMurilo-main> Invoke-RestMethod -Uri "http://localhost:8080/health" -Method Get

situacao
--------
ok
```
Health check dando OK

![Img site health check ok](img/prova1.jpeg)

E dos logs do docker compose + img:


![imagemdeprova3](img/prova3.png)

```
[GIN-debug] Listening and serving HTTP on :8080

backend-telemetria  | 2026/03/30 03:49:04 backend subindo na porta :8080

backend-telemetria  | [GIN] 2026/03/30 - 03:49:17 | 200 |      157.04µs |      172.19.0.1 | GET      "/health"
```

![imagemdeprova4](img/prova4.png)

mudança para potenciometro após mudar o código para deixar de simular e ser mais direta (e aproveitar para observar mudança)

```
PS C:\Users\CeciliaCoelho\Documents\GitLab\PonderadaBackInfraMurilo-main> docker compose exec postgres psql -U postgres -d telemetria -c "SELECT id_dispositivo, observado_em, tipo_sensor, natureza_leitura, valor_coletado FROM leituras_telemetria ORDza_za_za_za_za_za_leitura | valor_coletado
----------------+------------------------+---------------+------------------+----------------
za_leitura | valor_coletado
----------------+------------------------+---------------+------------------+----------------
za_leitura | valor_coletado
----------------+------------------------+---------------+------------------+----------------
 pico-w-001     | 2026-03-29 00:00:00+00 | temperatura   | analogico        | 73.45 za_leitura | valor_coletado
----------------+------------------------+---------------+------------------+----------------
 pico-w-001     | 2026-03-29 00:00:00+00 | temperatura   | analogico        | 73.45za_leitura | valor_coletado
----------------+------------------------+---------------+------------------+----------------
za_leitura | valor_coletado
----------------+------------------------+---------------+------------------+----------------
za_leitura | valor_coletado
za_leitura | valor_coletado
za_leitura | valor_coletado
----------------+------------------------+---------------+------------------+----------------
 pico-w-001     | 2026-03-29 00:00:00+00 | temperatura   | analogico        | 73.45
 pico-w-001     | 2026-03-29 00:00:00+00 | temperatura   | analogico        | 73.45
 pico-w-01      | 2026-03-29 12:00:00+00 | potenciometro | analogico        | 52.3
```




## WokWi


![imagemdeprova2](img/prova2.png)

> **Atenção** **VÍDEO ABAIXO**

[Link para um vídeo de demonstração](https://drive.google.com/file/d/11bPKi0wBBfbKFpFwm1acsPeJeCSzxEBx/view?usp=sharing)



```
=== Pico W Telemetria iniciado ===
Backend: http://192.168.15.100:8080/telemetria
[FILA] enfileirada (potenciometro/analogico=3.300). pendentes=1
[ANALOG] media=3.300 V
[FILA] enfileirada (presenca_simulada/discreto=1). pendentes=2
[DIGITAL] estado estavel mudou para 1
[FILA] enfileirada (presenca_simulada/discreto=0). pendentes=3
[DIGITAL] estado estavel mudou para 0
[FILA] enfileirada (presenca_simulada/discreto=1). pendentes=4
[DIGITAL] estado estavel mudou para 1
[WIFI] reconectando ao SSID 'Wokwi-GUEST'...
[FILA] enfileirada (presenca_simulada/discreto=0). pendentes=5
[DIGITAL] estado estavel mudou para 0
[FILA] enfileirada (potenciometro/analogico=1.941). pendentes=6
[ANALOG] media=1.941 V
[FILA] enfileirada (presenca_simulada/discreto=1). pendentes=7
[DIGITAL] estado estavel mudou para 1
[FILA] enfileirada (presenca_simulada/discreto=0). pendentes=8
[DIGITAL] estado estavel mudou para 0
[FILA] enfileirada (presenca_simulada/discreto=1). pendentes=9
[DIGITAL] estado estavel mudou para 1
[FILA] enfileirada (presenca_simulada/discreto=0). pendentes=10
[DIGITAL] estado estavel mudou para 0
[FILA] enfileirada (presenca_simulada/discreto=1). pendentes=11
[DIGITAL] estado estavel mudou para 1
[FILA] enfileirada (presenca_simulada/discreto=0). pendentes=12
[DIGITAL] estado estavel mudou para 0
[FILA] enfileirada (potenciometro/analogico=0.342). pendentes=13
[ANALOG] media=0.342 V
[FILA] enfileirada (presenca_simulada/discreto=1). pendentes=14
[DIGITAL] estado estavel mudou para 1
[FILA] enfileirada (presenca_simulada/discreto=0). pendentes=15
[DIGITAL] estado estavel mudou para 0
```
