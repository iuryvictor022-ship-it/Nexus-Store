(() => {
"use strict";
const catalog=Array.isArray(window.NEXUS_CATALOG)?window.NEXUS_CATALOG:[];
const $=s=>document.querySelector(s);
const grid=$("#gameGrid"),empty=$("#emptyState"),search=$("#searchInput"),modal=$("#gameModal"),toast=$("#toast");
const favoritesKey="nexus-store-favorites-v1";
let favorites=new Set(),activeFilter="all",activeView="discover",activeGame=null,toastTimer;
try{favorites=new Set(JSON.parse(localStorage.getItem(favoritesKey)||"[]"));}catch(_){}
const safeUrl=value=>{try{const u=new URL(value);return u.protocol==="https:"?u.href:"";}catch(_){return "";}};
const showToast=message=>{toast.textContent=message;toast.classList.add("is-visible");clearTimeout(toastTimer);toastTimer=setTimeout(()=>toast.classList.remove("is-visible"),2200);};
const saveFavorites=()=>{try{localStorage.setItem(favoritesKey,JSON.stringify([...favorites]));}catch(_){}$("#favoriteCount").textContent=String(favorites.size);};
const filteredGames=()=>{const q=search.value.trim().toLocaleLowerCase("pt-BR");return catalog.filter(g=>(activeFilter==="all"||g.category===activeFilter)&&[g.title,g.description,g.category,g.platform].join(" ").toLocaleLowerCase("pt-BR").includes(q)&&(activeView!=="favorites"||favorites.has(g.title)));};
const render=()=>{const games=filteredGames();$("#resultCount").textContent=games.length+(games.length===1?" PROJETO":" PROJETOS");grid.innerHTML="";
games.forEach(game=>{const card=document.createElement("button");card.type="button";card.className="game-card";card.setAttribute("aria-label","Ver detalhes de "+game.title);
const cover=document.createElement("div");cover.className="game-cover";
if(game.cover&&safeUrl(game.cover)){const img=document.createElement("img");img.src=safeUrl(game.cover);img.alt="Capa de "+game.title;img.loading="lazy";cover.append(img);}else{cover.style.setProperty("--cover",game.color||"#263b2b");const mark=document.createElement("span");mark.className="cover-monogram";mark.textContent=game.monogram||"NX";cover.append(mark);}
const label=document.createElement("span");label.className="game-label";label.textContent=(game.category||"homebrew").toUpperCase();cover.append(label);
const info=document.createElement("div");info.className="game-info";const title=document.createElement("h3");title.textContent=game.title;const desc=document.createElement("p");desc.textContent=game.description||"Projeto da comunidade.";
const bottom=document.createElement("div");bottom.className="game-card-bottom";const platform=document.createElement("span");platform.textContent=game.platform||"PLAYSTATION";const arrow=document.createElement("span");arrow.className="card-arrow";arrow.textContent="↗";bottom.append(platform,arrow);info.append(title,desc,bottom);card.append(cover,info);card.addEventListener("click",()=>openModal(game));grid.append(card);});
empty.hidden=games.length>0;grid.hidden=games.length===0;};
const openModal=game=>{activeGame=game;$("#modalTitle").textContent=game.title;$("#modalDescription").textContent=game.description||"Projeto independente da comunidade.";$ ("#modalMeta").textContent=[game.platform||"PLAYSTATION",(game.category||"homebrew").toUpperCase()].join("  •  ");$("#favoriteButton").textContent=favorites.has(game.title)?"Remover da minha lista":"Adicionar à minha lista";const link=safeUrl(game.officialUrl);$("#officialLink").href=link||"#";$("#officialLink").hidden=!link;const size=game.packageSize||"Não informado";const version=game.version||"Não informada";$("#modalPackageInfo").textContent="Tamanho do pacote: "+size+"  •  Versão: "+version+"  •  Download direto: "+(game.downloadUrl?"disponível":"não cadastrado");const download=safeUrl(game.downloadUrl);const downloadLink=$("#downloadLink");downloadLink.href=download||"#";downloadLink.hidden=!download;downloadLink.setAttribute("aria-label",download?"Baixar "+game.title+" no console":"Download indisponível");modal.hidden=false;$("#closeModal").focus();};
const closeModal=()=>{modal.hidden=true;activeGame=null;};
$("#closeModal").addEventListener("click",closeModal);modal.addEventListener("click",e=>{if(e.target===modal)closeModal();});
$("#favoriteButton").addEventListener("click",()=>{if(!activeGame)return;if(favorites.has(activeGame.title)){favorites.delete(activeGame.title);showToast("Removido da sua lista.");}else{favorites.add(activeGame.title);showToast("Adicionado à sua lista.");}saveFavorites();$("#favoriteButton").textContent=favorites.has(activeGame.title)?"Remover da minha lista":"Adicionar à minha lista";render();});
document.querySelectorAll("[data-filter]").forEach(b=>b.addEventListener("click",()=>{document.querySelectorAll("[data-filter]").forEach(x=>x.classList.remove("is-selected"));b.classList.add("is-selected");activeFilter=b.dataset.filter;render();}));
document.querySelectorAll("[data-view]").forEach(b=>b.addEventListener("click",()=>{document.querySelectorAll("[data-view]").forEach(x=>x.classList.remove("is-active"));b.classList.add("is-active");activeView=b.dataset.view;if(activeView==="about")$("#sobre").scrollIntoView({behavior:"smooth"});else $("#catalogo").scrollIntoView({behavior:"smooth"});render();}));
search.addEventListener("input",render);$("#browseButton").addEventListener("click",()=>$("#catalogo").scrollIntoView({behavior:"smooth"}));
document.addEventListener("keydown",e=>{if(e.key==="Escape"&&!modal.hidden)closeModal();if(e.key==="/"&&modal.hidden&&document.activeElement!==search){e.preventDefault();search.focus();}});
saveFavorites();render();
})();