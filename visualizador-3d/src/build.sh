#!/bin/sh
# Gera ../index.html (página única, sem dependências externas além da fonte do Google)
# Requisitos: Node.js; na pasta src: npm install three@0.170.0 esbuild
set -e
cd "$(dirname "$0")"
cat helpers.js scenes.js > app.js
npx esbuild app.js --bundle --minify --format=iife --outfile=app.min.js
node -e "const fs=require('fs');const js=fs.readFileSync('app.min.js','utf8').replace(/<\/script/g,'<\\\\/script');fs.writeFileSync('../index.html',fs.readFileSync('index.src.html','utf8').replace('<script>/*APP*/</script>','<script>'+js+'</script>'))"
rm app.js app.min.js
echo "ok: ../index.html"
