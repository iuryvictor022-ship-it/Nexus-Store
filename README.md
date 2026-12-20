# Nexus Store

A Nexus Store agora é uma experiência web em HTML, CSS e JavaScript, pensada para navegador de desktop, celular e para testes no navegador do PS4.

## Prévia
Abra o arquivo index.html localmente ou baixe o artefato nexus-store-preview na aba Actions.

## Publicar com GitHub Pages
1. Em Settings → Pages, escolha GitHub Actions como fonte de publicação.
2. Execute manualmente o workflow Deploy Nexus Store to GitHub Pages na aba Actions.
3. Quando o deploy terminar, o GitHub mostrará o endereço público do site em Settings → Pages.

Atenção: este repositório está privado. No GitHub Free, a publicação de Pages a partir de um repositório privado pode exigir um plano pago. Não alterei a privacidade do repositório. Se o Pages não permitir ativação, será necessário publicar o repositório como público (somente se você concordar) ou usar um serviço de hospedagem compatível.

## Catálogo
Os dados ficam em catalog.js. O catálogo começa vazio intencionalmente: não há jogos fictícios ou links de download inventados. Cadastre apenas projetos reais com página oficial e permissão de distribuição. Campos disponíveis:
- title: nome do projeto;
- category: homebrew, opensource ou free;
- description: descrição curta;
- platform: plataforma/compatibilidade;
- officialUrl: página oficial HTTPS;
- downloadUrl: link HTTPS direto para um pacote PKG cuja distribuição seja autorizada; sem esse campo, o botão de download não aparece;
- cover: URL HTTPS opcional para capa autorizada;
- monogram e color: alternativa visual quando não houver capa.

## Recursos
- Layout responsivo e identidade visual verde/grafite.
- Busca e filtros de categoria.
- Minha lista com favoritos salvos no navegador.
- Fichas de detalhes com link oficial validado como HTTPS.
- Botão “Baixar no console” quando houver um link HTTPS de pacote autorizado. O navegador do PS4 pode iniciar o download, mas a instalação automática não é garantida.
- Atalhos de teclado: / para busca e Esc para fechar detalhes.
- Compatibilidade com navegação por teclado/controle, sujeita aos recursos do navegador do PS4.

A Nexus Store é um catálogo comunitário. Ela não hospeda nem distribui jogos comerciais.
