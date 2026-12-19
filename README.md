# Nexus-Store

Loja de catálogo para PS4 desbloqueado, com identidade visual verde e preta.

## Versão de interface
- Catálogo demonstrativo com busca, filtros, fichas e favoritos.
- Prévia web disponível em \`index.html\`.
- Build de prévia gera um ZIP; ele não é instalável no PS4.

## Versão nativa PS4
A pasta \`ps4/\` contém uma primeira implementação nativa em C++/SDL2:
- Interface 1920x1080 com identidade Nexus.
- Navegação por teclado e eventos de controle/joystick.
- Tela de detalhes e alternância de favoritos.
- Conteúdo demonstrativo, sem downloads comerciais.

O workflow **Build Nexus-Store PS4 PKG** baixa o OpenOrbis Toolchain 0.5.4, compila o código e tenta gerar um pacote \`.pkg\` com metadados e ícone. O build só será considerado concluído se o arquivo PKG existir e não estiver vazio.

## Limitações importantes
- Um build bem-sucedido confirma que o pacote foi gerado, mas não prova que ele inicia no console. É necessário testar no PS4 e conferir compatibilidade com o firmware/ambiente homebrew.
- Esta é uma primeira shell nativa; catálogo online, rede, fontes oficiais, instalação/gerenciamento de apps e persistência de favoritos ainda não foram implementados.
- O catálogo futuro deve conter apenas homebrew, software open-source e conteúdos que possam ser distribuídos legalmente.