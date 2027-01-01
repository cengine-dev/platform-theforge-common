// Cria um jogo que ja compila, abre e tem testes, a partir do `modelo/`.
//
//   node tools/novo-jogo.js ../fuga-da-torre "Fuga da Torre"
//
// A pasta tem de ser nova, e irma da do The-Forge. As versoes da cengine e do casco sao as das pastas ao lado, que
// precisam estar publicadas: para outras, `--cengine=0.50.0` e `--casco=0.56.0`.
const fs = require('fs'), path = require('path'), crypto = require('crypto');

const opcao = nome => (process.argv.find(a => a.startsWith(`--${nome}=`)) || '').split('=')[1];
const [pasta, titulo] = process.argv.slice(2).filter(a => !a.startsWith('--'));
if (!pasta || !titulo) {
  console.error('uso: node tools/novo-jogo.js <pasta> "<Titulo>" [--cengine=x.y.z] [--casco=x.y.z]');
  process.exit(2);
}
if (!/^[\x20-\x7e]+$/.test(titulo) || /["\\<>&]/.test(titulo)) {
  console.error('o titulo vai para dentro do codigo: so letras sem acento, numeros, espaco e pontuacao simples');
  process.exit(2);
}
const casco = path.join(__dirname, '..'), destino = path.resolve(pasta);
if (fs.existsSync(destino) && fs.readdirSync(destino).length) {
  console.error(`${destino} ja existe e nao esta vazia`);
  process.exit(2);
}
if (!fs.existsSync(path.join(destino, '..', 'The-Forge'))) console.warn('aviso: nao ha um The-Forge ao lado dessa pasta, e sem ele o jogo nao compila');

const versao = (arquivo, conta) => fs.existsSync(arquivo) ? (fs.readFileSync(arquivo, 'utf8').match(conta) || [])[1] : undefined;
const cengine = opcao('cengine') || versao(path.join(casco, '..', 'cengine', 'CMakeLists.txt'), /project\(cengine VERSION ([\d.]+)/);
const doCasco = opcao('casco') || versao(path.join(casco, 'src/TheForgeCommon/TheForgeCommon.props'), /<TheForgeCommonVersion>([\d.]+)</);
if (!cengine) {
  console.error('nao achei a cengine ao lado: diga a versao com --cengine=x.y.z');
  process.exit(2);
}

// "Fuga da Torre" vira FugaDaTorreForge, o projeto, e fuga-da-torre, o do CMake.
const palavras = titulo.match(/[A-Za-z0-9]+/g) || [];
const nome = palavras.map(p => p[0].toUpperCase() + p.slice(1)).join('') + 'Forge';
if (!/^[A-Za-z]/.test(nome) || !palavras.length) {
  console.error('o titulo precisa comecar com uma letra');
  process.exit(2);
}
const trocas = {
  __NOME__: nome, __TITULO__: titulo, __CHAVE__: palavras.join('-').toLowerCase(), __GUID__: crypto.randomUUID().toUpperCase(),
  __CENGINE__: cengine, __CASCO__: doCasco,
};

function copiar(de, para) {
  fs.mkdirSync(para, { recursive: true });
  for (const f of fs.readdirSync(de, { withFileTypes: true })) {
    const origem = path.join(de, f.name);
    const alvo = path.join(para, f.name === 'gitignore' ? '.gitignore' : f.name.replace('ModeloForge', nome));
    if (f.isDirectory()) copiar(origem, alvo);
    else if (f.name.endsWith('.bin')) fs.copyFileSync(origem, alvo);
    else {
      let t = fs.readFileSync(origem, 'utf8');
      for (const [a, b] of Object.entries(trocas)) t = t.split(a).join(b);
      if (f.name.endsWith('.bat')) t = t.replace(/\r?\n/g, '\r\n'); // o cmd se perde sem isso
      fs.writeFileSync(alvo, t);
    }
  }
}
copiar(path.join(casco, 'modelo'), destino);
console.log(`${titulo}: ${destino}\ncengine ${cengine}, casco ${doCasco}\nAgora: compilar.bat, nessa pasta. Por onde comecar: AGENTS.md`);
