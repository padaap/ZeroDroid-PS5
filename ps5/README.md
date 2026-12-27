# ZeroDroid PS5 Edition · 0.1.0 alfa

Cliente experimental em C++17 baseado no [ZeroDroid 0.8.2](https://github.com/elzerdodata/ZERODROID/tree/39bc28508d1ec316bc63c412fe5e2612b137661c). As alterações estão na pasta `ps5` e nos componentes compartilhados sob `switch/src`. O projeto é independente da Sony e do Boosteroid.

**A compatibilidade com o firmware 13.60 está em aberto.** O ELF foi compilado para o alvo de PS5 e inspecionado no Linux. Ainda não houve execução em um console nem uma sessão autenticada no serviço. O arquivo exige um ambiente de execução de aplicativos homebrew compatível, autorizado e já disponível no aparelho. Um PS5 de varejo não instala um ELF avulso como jogo. O projeto não instala firmware, não inclui ferramentas de modificação do console e não substitui a assinatura ou as licenças dos jogos.

## Como funciona

Os jogos rodam nos servidores do Boosteroid. O aplicativo recebe a imagem e o som, apresenta o vídeo na TV e envia as ações do controle. O celular serve para confirmar o login pelo QR Code. Todas as telas do aplicativo estão em português do Brasil. A interface do serviço no celular, os nomes do catálogo e o idioma de cada jogo dependem do provedor.

1. Com o aplicativo aberto, leia o QR Code no celular. Confira o domínio `cloud.boosteroid.com` antes de confirmar sua conta. O código expira em cinco minutos e pode ser renovado.
2. Após a autorização, o cliente consulta o perfil e os jogos adicionados à conta. Use o direcional ou o analógico esquerdo para navegar e X para solicitar a partida.
3. O cliente solicita uma máquina e usa o canal de controle do Boosteroid. A negociação pode selecionar a rota WebRTC ou a rota UDP nativa herdada do projeto. A resolução solicitada é 1280 × 720, com limite de 60 quadros por segundo. A taxa efetiva não foi medida.
4. Na fila, círculo cancela. Dentro do jogo, L1 + R1 + OPTIONS encerra a transmissão e volta à biblioteca.

### Comandos

| Tela | Ação | DualSense |
| --- | --- | --- |
| Login | Gerar outro código ou fechar | X ou círculo |
| Biblioteca | Trocar entre Todos, Favoritos e Recentes | L1 ou R1 |
| Biblioteca | Avançar ou recuar uma página | Direita ou esquerda |
| Biblioteca | Abrir o jogo | X |
| Biblioteca | Marcar ou desmarcar favorito | Quadrado |
| Biblioteca | Pesquisar na aba ou limpar a busca | Triângulo |
| Biblioteca | Atualizar os jogos | R3 |
| Biblioteca | Sair da conta ou fechar o cliente | OPTIONS ou círculo |
| Jogo | A, B, X e Y do controle remoto | X, círculo, quadrado e triângulo |
| Jogo | Voltar e iniciar | Clique no touchpad e OPTIONS |
| Jogo | Guia | L3 + R3 |
| Jogo | Encerrar | L1 + R1 + OPTIONS |

Os dois analógicos, o direcional e os gatilhos L2/R2 usam o mapeamento do SDL2 para o PS5. O cliente encaminha a vibração básica. Os efeitos adaptativos dos gatilhos não foram implementados.

### Conta e histórico

O QR e os tokens ficam na memória do processo. Fechar o cliente exige um novo login. O aplicativo consulta a lista de jogos no Boosteroid em páginas de até 50 itens. A ação de atualizar preserva a lista anterior em caso de falha.

**Favoritos e os últimos 30 jogos são locais.** O cliente original não fornece uma API de sincronização dessas listas entre dispositivos. O arquivo em `/data/ZeroDroid-PS5/<identificador>.json` contém IDs dos jogos, separados por conta. Se faltar o identificador da conta ou permissão de gravação, os dados valem apenas enquanto o aplicativo estiver aberto. A pasta é compartilhada e os IDs não são criptografados. O histórico só registra uma partida depois do primeiro quadro exibido.

As capas usam HTTPS e são carregadas apenas do domínio do Boosteroid e de seus subdomínios. Outros endereços, imagens indisponíveis ou falhas de rede deixam o símbolo do ZeroDroid na tela. O cliente não abre um navegador no console.

## Compilação

Ambiente utilizado em Linux x86-64 com Clang, LLVM e LLD 19.1.7, GNU Make, CMake 3.31.6, NASM 2.16.03, Git, Bash, binutils, Python 3, curl, unzip, tar, xz, bzip2, pkg-config e utilitário file. Use um diretório de trabalho sem espaços. A primeira compilação precisa de acesso à internet. O diretório `ps5/build` é gerado.

A partir da raiz do repositório, com os pré-requisitos no PATH, execute os comandos abaixo.

```sh
cd ps5
bash tools/sdk.sh
make -j2 release
```

O script baixa o [SDK comunitário v0.50](https://github.com/ps5-payload-dev/sdk/releases/tag/v0.50) e as bibliotecas do [Pacbrew v0.41.1](https://github.com/ps5-payload-dev/pacbrew-repo/releases/tag/v0.41.1), valida SHA-256 e faz a extração local. O Makefile utiliza essa instalação por padrão. Se já existir uma variável `PS5_PAYLOAD_SDK`, ela deve apontar para uma instalação equivalente com as bibliotecas do Pacbrew.

O resultado está em `build/release/ZeroDroid-PS5.elf`. Os certificados e as fontes estão embutidos. O arquivo `build/release/SHA256SUMS` permite conferir a integridade. O comando `make verify` examina o ELF com símbolos e confirma a arquitetura, dependências e rotinas principais. A etapa de lançamento remove símbolos desnecessários e compara os cabeçalhos de programa, a tabela dinâmica e os símbolos dinâmicos antes e depois.

### Decisões de portabilidade

| Componente | Implementação |
| --- | --- |
| Vídeo | FFmpeg 7.1.6 compilado só com o decodificador H.264. Decodificação por software em uma thread separada. Envio de I420 ao SDL2 na thread da tela. |
| Áudio | Opus estéreo a 48 kHz, reordenação de pacotes e fila limitada no SDL2. |
| Hardware | SDL2 do Pacbrew vinculado a SceVideoOut, SceAudioOut, ScePad e SceUserService. |
| Rede | HTTPS com curl e OpenSSL, WebSocket TLS com Mbed TLS 3.6.8 e certificados do repositório. |
| WebRTC | libpeer na revisão `9319aa434cb9e893faed0293ba9d2a21eca59c8b`, patch do ZeroDroid, libsrtp e usrsctp fixados pelos submódulos. O SDK declara `timingsafe_bcmp` sem fornecer a implementação. O adaptador usa `CRYPTO_memcmp` do OpenSSL. |

### Verificação local

Para os testes de Linux, use também g++, FFmpeg com libx264 e cabeçalhos de desenvolvimento de SDL2, SDL2_image, SDL2_ttf, OpenSSL, libcurl, libavcodec, libavutil e Opus. Execute `make full-check` em `ps5`. O controle e os dispositivos de saída são virtuais. A biblioteca usa dados fictícios e as respostas HTTP são simuladas. A oferta WebRTC é gerada sem servidor remoto. O código de teste fica fora do ELF.

### O que ainda precisa de validação no PS5

- Confirmar em hardware a inicialização, a exibição da tela e a leitura do DualSense no firmware 13.60.
- Autenticar uma conta autorizada, comparar o catálogo com a conta e verificar a persistência de favoritos e recentes.
- Iniciar uma partida licenciada, conferir imagem, som, gatilhos e latência, encerrar e iniciar uma segunda sessão.
- Testar uma queda de rede e confirmar que a sessão remota foi liberada. A comunicação de encerramento é uma tentativa e pode falhar sem conexão.

Ao registrar um problema, informe firmware, versão, etapa e mensagem exibida. Não compartilhe o QR Code, tokens, endereços assinados de sessão ou dados da conta.

## Licenças

Consulte `../LICENSE`, `../THIRD_PARTY_NOTICES.md`, `licenses/` e `assets/FONT-LICENSE.txt`. As bibliotecas são vinculadas estaticamente, salvo os módulos de sistema do PS5. Os scripts preservam as referências das dependências para recompilação. Antes de redistribuir um binário, verifique as exigências de fornecimento de código-fonte e das licenças de todos os componentes.
