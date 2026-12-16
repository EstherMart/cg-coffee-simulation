<h1 align="center">☕ cg-coffee-simulation</h1>

<p align="center">
  Uma cafeteria 3D renderizada por <b>ray casting</b>, escrita do zero em <b>C++17</b>, sem bibliotecas gráficas.
</p>

<p align="center">
  <img alt="C++17" src="https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white">
  <img alt="CMake" src="https://img.shields.io/badge/CMake-%E2%89%A53.16-064F8C?logo=cmake&logoColor=white">
  <img alt="Sem dependências" src="https://img.shields.io/badge/render-sem%20depend%C3%AAncias-success">
  <img alt="Testes" src="https://img.shields.io/badge/testes-ctest-brightgreen">
</p>

<p align="center">
  <img src="docs/imagens/cena-final.png" alt="Cafeteria renderizada por ray casting" width="400">
  <img src="docs/imagens/cafeteria-referencia.png" alt="Imagem de referencia" width="400">
</p>

<p align="center"><i>À esquerda, a vista final (500x500) do nosso ray casting; à direita, a referência que inspirou a cena.</i></p>

---

## 📖 Sobre o projeto

Trabalho final de Computação Gráfica I: uma **cafeteria** com balcão, máquina de café, moedores,
prateleiras com copos e bules, luminárias pendentes, mesas com xícaras, cadeiras e uma janela por onde
entra o sol.

Cada pixel dispara um raio a partir da câmera. O objeto mais próximo atingido é sombreado pelo modelo de
Phong, e um raio de sombra é lançado até cada luz. Tudo é calculado na CPU: interseções, iluminação,
texturas, leitura de PNG (com o nosso próprio zlib), transformações e projeções.

O **OpenGL só aparece na janela opcional** (`coffee_gui`), e apenas para exibir os pixels já calculados.

## ✨ Funcionalidades

- **Formas:** esfera, cilindro e cone (com eixo arbitrário) e malhas de triângulos (caixas, quadriláteros, OBJ).
- **Materiais e textura:** 19 materiais Phong; piso com textura PNG mapeada por UV.
- **Transformações:**
  - translação, escala e rotação em x, y e z;
  - rotação em eixo arbitrário (quatérnio);
  - cisalhamento e espelho em plano arbitrário.
- **Luzes:** ambiente, pontual, direcional (sol pela janela) e spot (pendentes), todas com sombra.
- **Câmera:** Eye, At, Up, distância focal e janela; zoom in e zoom out.
- **Projeções:** perspectiva (vistas com 1, 2 e 3 pontos de fuga), ortográfica e oblíqua.
- **Interatividade:**
  - pick (objeto no pixel);
  - terminal para transformar objetos e mover a câmera;
  - janela GLUT com clique e atalhos.
- **Testes:** 16 executáveis com `ctest`.

Onde cada requisito está no código: [`docs/REQUISITOS.md`](docs/REQUISITOS.md).
Preparação para a arguição: [`docs/ARGUICAO.md`](docs/ARGUICAO.md).

## 🛠️ Como compilar

Pré-requisitos: `g++` ou `clang++` com C++17, e `cmake` >= 3.16.

A janela é opcional e precisa de OpenGL + GLUT:
- **macOS:** já vem instalado.
- **Linux:** `sudo apt install freeglut3-dev`.
- **Windows (MSYS2):** `pacman -S mingw-w64-x86_64-freeglut`.

Sem GLUT, o CMake só deixa de compilar o `coffee_gui`.

```bash
git clone https://github.com/EstherMart/cg-coffee-simulation.git
cd cg-coffee-simulation
cmake -S . -B build
cmake --build build
(cd build && ctest --output-on-failure)   # testes (opcional)
```

Rode os comandos a partir da **raiz do repositório**: a textura e a cadeira são lidas de `assets/`.

## 🖼️ Como visualizar a cena

```bash
./build/coffee                                   # vista final em output/coffee.png
./build/coffee --list-views                      # final, zoom_in, zoom_out, fuga1, fuga2, fuga3, orto, obliqua
./build/coffee --view fuga3 --out output/fuga3.png
./build/coffee --size 800                        # imagem 800x800
open output/coffee.png                           # macOS (Linux: xdg-open)
```

**Print do cenário final:** `./build/coffee --view final --out docs/imagens/cena-final.png`

## 🎮 Terminal interativo

```bash
./build/coffee --interactive                     # digite help para ver os comandos
./build/coffee --interactive < demos/arguicao.txt  # roteiro pronto da apresentação
```

Cada comando que muda a cena regrava `output/interativo.png`. Abra de novo a imagem
(`open output/interativo.png`) para ver o resultado, ou use a janela (`coffee_gui`), que atualiza sozinha.

```
> translate stool_1 0.4 0 0          # move a banqueta 1 (perna + assento) 0.4 em x
> moveto stool_2 5.5 0.9             # leva a banqueta 2 até x = 5.5, z = 0.9 (altura mantida)
> rotate chair_2 y 45                # gira a cadeira 45° em y, em torno do próprio centro
> rotate chair_2 y 45 pivot pick     # gira em torno do ponto do último pick (ou: pivot px py pz)
> rotate table2_cup axis 1 1 0 30    # gira 30° em torno do eixo (1,1,0) (quatérnio)
> scale sugar_bowl* 1.5              # aumenta o açucareiro 1.5x
> shear coffee_bag_2 xy 0.4          # cisalha um pacote de café
> mirror stool_2 3.6 0 0 1 0 0       # espelha a banqueta 2 no plano x = 3.6
> color chair_1 0 0 1                # pinta a cadeira de azul (r g b de 0 a 1)
> light                              # lista as luzes com posição, direção e abertura
> light spot_2 cutoff 15             # muda uma luz (também: pos, dir, exp, color, on, off)
> pick 250 250                       # objeto e ponto 3D no pixel (250, 250)
> zoom 0.5                           # zoom in (2 = zoom out)
> view fuga2                         # troca para a vista com 2 pontos de fuga
> camera eye 4 1.7 6                 # muda o Eye (também: at, up, d, window)
```

- Rotação, escala e cisalhamento são feitos em torno do próprio objeto, a menos que o comando termine com `pivot px py pz` ou `pivot pick`.
- Um nome sem correspondência exata pega o grupo de peças com o mesmo prefixo (`stool_1` → `stool_1_leg` e `stool_1_seat`).
- Com asterisco, o objeto com todas as peças: `sugar_bowl*` é o açucareiro inteiro; `sugar_bowl`, só o corpo.
- `undo` desfaz a última mudança de objeto, cor ou luz; `reset` volta ao início.
- Use `list` para ver os nomes.

## 🪟 Janela (opcional)

```bash
./build/coffee_gui          # 500x500
./build/coffee_gui 900      # já abre grande, bom para o projetor
```

A janela pode ser aumentada arrastando a borda. A cena é renderizada de novo no tamanho novo.
Lista de objetos e comandos prontos para apresentar: seção 6 de [`docs/ARGUICAO.md`](docs/ARGUICAO.md).

- **Clique:** pick (mostra nome e ponto 3D no terminal e destaca o objeto em amarelo).
- **`1`–`8`:** vistas.
- **`+` / `-`:** zoom.
- **`p` / `o` / `b`:** perspectiva, ortográfica e oblíqua.
- **Setas e PgUp/PgDn:** movem o objeto selecionado.
- **`r` / `R`:** giram o objeto selecionado.
- O terminal continua aceitando os comandos acima ao mesmo tempo (exceto no Windows, onde a janela usa só mouse e teclado).

---

Onde está cada requisito: [`docs/REQUISITOS.md`](docs/REQUISITOS.md). Estrutura do código e preparação
para a arguição: [`docs/ARGUICAO.md`](docs/ARGUICAO.md).
