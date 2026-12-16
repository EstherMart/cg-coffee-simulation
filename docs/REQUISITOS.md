# Requisitos: onde e como cada um foi implementado

Mapa de cada requisito da apresentação final para o código, a cena e a forma de demonstrar.
Os caminhos são relativos à raiz do repositório. Os nomes entre aspas são objetos da cena
(use `list` no terminal interativo para ver todos).

**Regra geral do projeto:** todo o pipeline gráfico (raios, interseções, iluminação, sombras,
texturas, leitura de PNG/zlib, transformações, projeções e pick) é escrito à mão em C++17.
A única biblioteca externa é **OpenGL + GLUT/freeglut, só na janela opcional** (`coffee_gui`),
e ela apenas exibe os pixels já calculados (`glDrawPixels`).

Para demonstrar quase tudo de uma vez: `./build/coffee --interactive < demos/arguicao.txt`.

O código não cita números de requisito nos comentários. Este documento é o mapa entre os
requisitos e o código.

---

## Resumo

| Req. | Item | Status | Onde está no código | Onde aparece na cena / como mostrar |
|------|------|--------|---------------------|-------------------------------------|
| 1.1 | Coerência temática | ✅ | `src/scene/CoffeeShop.cpp` | cafeteria completa (balcão, prateleiras, mesas, janela) |
| 1.2 | Primeiro octante | ✅ | constantes `kRoomMin = 0.1` em `CoffeeShop.cpp`; teste `coffeeShopObjectsAreInFirstOctant` | o terminal avisa se uma transformação tirar um objeto do octante |
| 1.3.1 | Esfera, cilindro, cone, malha | ✅ | `src/geometry/` | macarons/açucareiro, mesas/xícaras, pendentes/funis, balcão/cadeiras |
| 1.3.2 | ≥ 4 materiais | ✅ (19) | constantes `k*` no topo de `CoffeeShop.cpp` | carvalho, mármore, cerâmica, aço, lousa, vidro fumê... |
| 1.3.3 | Textura | ✅ | `src/scene/Texture.*`, `src/io/Image.cpp` (`readPng`), `src/io/Zlib.cpp` | "floor" (piso de madeira PNG) |
| 1.4.1 | Translação | ✅ | `translate()` em `src/transform/Transform.cpp` | pacotes de café (`addCoffeeBag`); `translate stool_1 0.4 0 0` |
| 1.4.2 | Rotação em x, y, z | ✅ | `rotateX/Y/Z()` | "tray" (`rotateX(80)`), pacotes (`rotateY`), "coffee_bag_4" (`rotateZ(90)`) |
| 1.4.2 | Eixo arbitrário (quatérnio) | ✅ | `rotateAround()` + `src/math/Quaternion.h` | "menu_board_1" (eixo (0,1,0.3)), cadeiras; `rotate table2_cup axis 1 1 0 30` |
| 1.4.3 | Escala | ✅ | `scale()` | pacotes de café (cubo unitário escalado); `scale sugar_bowl* 1.5`, `scale table_leg 1 1.5 1` |
| 1.4.4 | Cisalhamento (+0.5) | ✅ | `shearXY..shearZY()` | "menu_board_1" (`shearZY(-0.18)`); `shear coffee_bag_2 xy 0.4` |
| 1.4.5 | Espelho em plano arbitrário (+0.5) | ✅ | `mirror(ponto, normal)` | "grinder_2" é o espelho de "grinder_1" no plano x = 4.1 |
| 1.5.1 | Luz pontual | ✅ | `PointLight` em `src/lighting/Light.h`; laço em `src/render/Shading.cpp` | luz do teto e da luminária da mesa |
| 1.5.2 | Spot (+1.0) | ✅ | `SpotLight`, `spotFactor()` em `Shading.cpp` | 3 pendentes sobre o balcão (`addPendantLamp`) |
| 1.5.3 | Direcional (+0.5) | ✅ | `DirectionalLight` | sol pela janela (mancha clara e sombras das mesas no piso) |
| 1.5.4 | Ambiente | ✅ | `Scene::ambientLight` | `buildCoffeeShop()` |
| 2.1 | Eye, At, Up | ✅ | `src/camera/Camera.h` | `camera eye/at/up x y z` |
| 2.2 | d e janela | ✅ | `focalDistance`, `xmin..ymax` | `camera d 1.5`, `camera window ...` |
| 3.1 | Perspectiva | ✅ | `Camera::rayThrough` (caso `Perspective`) | vista `final` |
| 3.1.1 | Zoom in / zoom out | ✅ | `Camera::zoom()` | vistas `zoom_in`/`zoom_out`; `zoom 0.5` / `zoom 2` |
| 3.1.2 | 1, 2 e 3 pontos de fuga (+0.5 cada) | ✅ | `src/scene/Views.cpp` | vistas `fuga1`, `fuga2`, `fuga3` |
| 3.2 | Ortográfica (+0.5) | ✅ | `rayThrough` (caso `Orthographic`) | vista `orto` |
| 3.3 | Oblíqua (+0.5) | ✅ | `rayThrough` (caso `Oblique`) | vista `obliqua` (gabinete 45°) |
| 4 | Sombra | ✅ | `Scene::isOccluded` + raio de sombra em `lightContribution()` | sombras das mesas, banquetas e cadeiras |
| 5.1 | Pick | ✅ | `src/ui/Pick.*` | `pick 250 250` ou clique na janela |
| 5.2 | Interface gráfica (bônus) | ✅ | `src/gui_main.cpp` (GLUT), `src/ui/Console.*` | `./build/coffee_gui` |
| 6 | Imagem ≥ 500×500 por ray casting | ✅ | `src/render/Renderer.cpp`, `--size` em `src/main.cpp` | `./build/coffee` (500×500 por padrão) |
| 7 | Criatividade e beleza | — | paleta, janela com sol, pendentes, prateleiras | `docs/imagens/cena-final.png` |

---

## 1. Definição do cenário

### 1.1 Coerência temática
A cena é uma cafeteria inspirada na referência `docs/imagens/cafeteria-referencia.png`. Mantivemos
o cenário original do grupo (balcão, máquina de café, banquetas, duas mesas, cadeiras OBJ e piso
de madeira) e acrescentamos elementos da referência: paleta clara (carvalho e bancada branca),
janela com moldura de madeira, prateleiras com copos, pacotes de café e bules moka, três
pendentes brancos, um quadro de menu, moedores e um prato de doces.

Cada grupo de objetos é montado por uma função `add*` em `src/scene/CoffeeShop.cpp`
(`addRoom`, `addCounter`, `addShelves`, `addPendantLamp`, `addSecondTable`...). Os objetos
compostos usam nomes com prefixo comum (`stool_1_leg`, `stool_1_seat`), e o terminal
transforma o grupo inteiro pelo prefixo (`translate stool_1 ...`).

### 1.2 Primeiro octante
- A sala vai de 0.1 a 6.1 em x e z, e de 0.1 a 3.1 em y. A margem de 0.1 mantém tudo estritamente positivo.
- O "céu" atrás da janela fica em x = 0.05, ainda positivo.
- O teste `coffeeShopObjectsAreInFirstOctant` (`tests/test_render.cpp`) percorre a caixa
  envolvente de **todos** os objetos e falha listando quem saiu. `coffeeShopUsesEveryLightType`
  (`tests/test_coffee_shop.cpp`) confere as spots.
- No terminal, toda transformação imprime a nova caixa e avisa
  `atencao: o objeto saiu do primeiro octante` se isso acontecer.

### 1.3.1 Tipos de objeto (`src/geometry/`)
Todas as formas implementam a interface `Shape` (`intersect`, `bounds`, `transform`, `canTransform`).

| Forma | Arquivo | Interseção | Exemplos na cena |
|-------|---------|------------|------------------|
| Esfera | `Sphere.cpp` | equação de 2º grau `|o + t d - c|² = r²` (`solveQuadratic` em `Quadratic.h`) | "sugar_bowl" (corpo do açucareiro), "macaron_*", lâmpadas |
| Cilindro | `Cylinder.cpp` | lateral: 2º grau na componente perpendicular ao eixo, limitada em altura; tampas: planos + teste de raio | mesas, xícaras, copos, corpo dos moedores, cabos |
| Cone | `Cone.cpp` | 2º grau do cone com eixo arbitrário + disco da base | cúpulas dos pendentes, funis (eixo `-y`), tampa das mokas |
| Malha | `TriangleMesh.cpp` | Möller-Trumbore por triângulo | piso, paredes, balcão, prateleiras, quadro de menu, pacotes, cadeiras (OBJ) |

- Cilindro e cone aceitam **eixo arbitrário** (o funil do moedor é um cone de cabeça para baixo).
- As malhas vêm das fábricas `TriangleMesh::box`/`quad` ou do leitor de OBJ (`src/io/ObjLoader.cpp`, usado em `assets/meshes/cadeira.obj`).
- **Aceleração:** cada objeto guarda uma caixa envolvente (`AABB`, `src/geometry/AABB.h`).
  `Scene::closestHit` e `isOccluded` descartam o objeto se o raio nem cruza a caixa (teste de slabs).

### 1.3.2 Materiais
- `Material` (`src/scene/Material.h`) guarda `ka`, `kd`, `ks`, brilho e uma textura opcional.
- A cena define 19 materiais no topo de `CoffeeShop.cpp`: piso, parede, teto, carvalho,
  madeira das cadeiras, mármore, cerâmica, kraft, aço, preto fosco, lousa, vidro fumê,
  terracota, vermelho da moka, dois doces, branco das cúpulas, lâmpada e céu.
- A lâmpada e o céu são "emissivos": como `ka` é alto, eles parecem acesos só com a luz
  ambiente. É um truque visual, não um modelo físico de emissão.

### 1.3.3 Textura
- **Leitura:** `Image::readPng` (`src/io/Image.cpp`) lê o PNG à mão: verifica o CRC de cada
  bloco, descompacta com o zlib/Deflate próprio (`src/io/Zlib.cpp`) e desfaz os 5 filtros por linha.
- **UV:** cada forma calcula `(u, v)` no `HitRecord`:
  - esfera: longitude e latitude;
  - cilindro e cone: ângulo e altura, com UV planar nas tampas;
  - malha: interpolação baricêntrica do UV dos cantos.
- **Amostragem:** `Texture::sample` (`src/scene/Texture.cpp`) faz interpolação bilinear com repetição (`repeatU/V`).
- **No sombreamento** (`shade`, `src/render/Shading.cpp`): com textura, `kd` vem da imagem e `ka` é multiplicado por ela.
- **Na cena:** "floor" usa `assets/textures/piso_madeira.png`, repetida 3×3 vezes.

### 1.4 Transformações (`src/transform/Transform.cpp`, `src/math/Mat4.*`)
Usamos matrizes 4×4 em coordenadas homogêneas com vetores-coluna (`M * p`). Em
`translate(...) * rotate(...) * scale(...)`, a escala é aplicada primeiro.

| Transformação | Função | Matriz / ideia |
|---------------|--------|----------------|
| Translação | `translate(dx, dy, dz)` | identidade com `(dx, dy, dz)` na 4ª coluna; não afeta vetores (w = 0) |
| Escala | `scale(sx, sy, sz)` | diagonal `(sx, sy, sz, 1)` |
| Rotação x/y/z | `rotateX/Y/Z(graus)` | matrizes clássicas; regra da mão direita |
| Eixo arbitrário | `rotateAround(eixo, graus, pivô)` | quatérnio `q = (cos θ/2, sen θ/2 · u)` → `Quaternion::toMat4()`, envolvido por `T(pivô) · R · T(-pivô)` |
| Cisalhamento | `shearXY(k)` ... `shearZY(k)` | identidade com `k` em `m[A][B]`: `A' = A + k·B` |
| Espelho | `mirror(ponto, normal)` | `p' = p - 2((p - ponto)·n) n` (Householder, det = -1) |

**Como as formas recebem uma matriz** (`Shape::transform` / `canTransform`):
- **Malha:** transforma todos os vértices. Quando há espelho (det < 0), reordena as faces para a normal continuar apontando para fora.
- **Esfera, cilindro e cone, com semelhança** (translação, rotação, espelho e escala uniforme):
  atualizam centro, eixo, raio e altura. O teste é `isSimilarity` (`src/geometry/Similarity.h`), que verifica `Lᵀ L = s² I`.
- **Esfera, cilindro e cone, com cisalhamento ou escala não uniforme:** a equação deixaria de valer,
  então a forma fica intacta dentro de um `AffineShape` (`src/geometry/AffineShape.cpp`). O **raio** vai para o
  espaço da forma por `M⁻¹`, a interseção é a de sempre, e o ponto e a normal voltam (a normal pela transposta da inversa).
- **Recusa sem exceção:** matriz sem inversa (achataria o objeto) devolve `TransformResult::NotSupported`, e o terminal explica.

**Onde cada transformação aparece na cena:**
- `addCoffeeBag`: cubo unitário → `scale(0.12, 0.20, 0.08)` → `rotateY` → `translate`, na ordem `T · R · S`. O "coffee_bag_4" também leva `rotateZ(90)` (deitado).
- "tray": cilindro achatado girado com `rotateX(80)` em torno do próprio centro, encostado no fundo do balcão.
- "menu_board_1": malha **cisalhada** com `shearZY(-0.18)` em torno da base, inclinando para trás,
  e depois girada -20° em torno do eixo **arbitrário** (0, 1, 0.3), por quatérnio
  (`rotateAround(...) * cisalhamento`: o cisalhamento é aplicado primeiro).
- "chair_1" e "chair_2": `rotateAround(eixo y, ângulo, base)`.
- "grinder_2_*": **espelho** de "grinder_1_*" no plano que passa por (4.1, 0, 0) com normal (1, 0, 0).

### 1.5 Fontes luminosas (`src/lighting/Light.h`, `src/render/Shading.cpp`)
Todas as fontes passam pela mesma função `lightContribution()`, que lança o raio de sombra
e soma difusa + especular de Phong. Cada tipo só muda a direção até a luz, a distância e a intensidade.

| Fonte | Direção até a luz | Distância (para a sombra) | Fator extra |
|-------|-------------------|---------------------------|-------------|
| Ambiente (1.5.4) | — | — | `ka ⊙ I_amb`, sem sombra |
| Pontual (1.5.1) | `normalize(posição - P)` | `|posição - P|` | — |
| Direcional (1.5.3) | `-normalize(direção)` | ∞ (qualquer objeto no caminho faz sombra) | — |
| Spot (1.5.2) | `normalize(posição - P)` | `|posição - P|` | `(cos θ)^expoente` se θ ≤ corte, senão 0 (e nem lança o raio de sombra) |

**Na cena:**
- **Pontuais:** uma no teto e outra logo abaixo da lâmpada da mesa. Ela fica fora da esfera da
  lâmpada; dentro dela, o raio de sombra bateria na própria esfera.
- **Spots:** uma em cada pendente do balcão, apontando para -y, com corte de 40° e expoente 6.
- **Direcional:** o sol, com direção (1, -0.55, -0.15), entra pela janela da parede esquerda.
  O quadrilátero do céu usa `castsShadow = false` (`Scene::add`) para não bloquear esse sol.

---

## 2. Câmera (`src/camera/Camera.*`)
- **Eye, At, Up:** viram a base ortonormal `w = normalize(eye - at)`, `u = normalize(up × w)`
  e `v = w × u`. A câmera olha na direção `-w`.
- **d (`focalDistance`)** é a distância do olho ao plano da janela. A **janela**
  (`xmin, xmax, ymin, ymax`) é o campo de visão em coordenadas de câmera.
- **Centro do pixel `(col, lin)`:** `x = xmin + (col + 0.5)·Δx/largura` e `y = ymax - (lin + 0.5)·Δy/altura`.
- **No terminal:** `camera` mostra tudo. `camera eye 4 1.7 6`, `camera at 2.4 1.1 1`,
  `camera up 0 1 0`, `camera d 1.5` e `camera window -0.5 0.5 -0.5 0.5` alteram cada parâmetro.

## 3. Projeções
Implementadas em `Camera::rayThrough`, com um `switch` no `enum class Projection`.

| Projeção | Origem do raio | Direção do raio |
|----------|----------------|-----------------|
| Perspectiva | `eye` | `normalize(u·x + v·y - w·d)` |
| Ortográfica | `eye + u·x + v·y` | `-w` (a mesma para todos os pixels) |
| Oblíqua | `eye + u·x + v·y` | `normalize(-w - f·(cos α·u + sen α·v))` |

- **Oblíqua:** `f = 1` é a cavaleira e `f = 0.5` é a gabinete. Cada unidade de profundidade
  desloca o ponto `f` na direção α. Nas projeções paralelas, a janela é medida em metros.
- **Zoom (3.1.1):** `Camera::zoom(f)` multiplica a meia-largura e a meia-altura da janela por `f`,
  mantendo o centro. Com `f < 1` a janela fica menor, o campo de visão diminui e a imagem aproxima
  (**zoom in**). Com `f > 1` acontece o contrário (**zoom out**). Aumentar `d` com a janela fixa
  tem o mesmo efeito (`camera d 2`).
- **Pontos de fuga (3.1.2)** (`src/scene/Views.cpp`): só a posição da câmera muda; o código da projeção é o mesmo.
  - `fuga1`: olhar paralelo a z (perpendicular à parede do fundo). Só as retas em z convergem.
  - `fuga2`: olhar horizontal, girado em y. As retas em x e z convergem e as verticais continuam paralelas.
  - `fuga3`: girado em y e inclinado para baixo. Retas em x, y e z convergem.
- **Testes:** `tests/test_camera.cpp` (raios de cada projeção e zoom) e `tests/test_views.cpp`
  (orientação de cada vista).

## 4. Sombra
Para cada luz, o raio de sombra sai do ponto atingido e vai até a luz. A origem é afastada
`1e-4` ao longo da normal, para o ponto não sombrear a si mesmo.

`Scene::isOccluded` devolve verdadeiro se algum objeto (com `castsShadow`) for atingido antes
da luz, e nesse caso a luz é ignorada nesse ponto. As superfícies têm duas faces: a normal é
virada para o lado do observador.

## 5. Interatividade
- **Pick (5.1)** (`src/ui/Pick.*`): `pick(cena, câmera, coluna, linha, ...)` lança **o mesmo raio
  primário** do render pelo pixel e devolve nome, ponto e distância (`std::optional`, sem
  exceção). No terminal, use `pick 250 250`. Na janela, clique: o nome e o ponto 3D aparecem no
  terminal e o objeto escolhido fica destacado em amarelo.
- **Interface (5.2):**
  - **Terminal** (`src/ui/Console.*`, `./build/coffee --interactive`): comandos de texto para
    transformar objetos (com ponto de referência opcional, `pivot`), mover para um ponto (`moveto`),
    mudar cor (`color`), luzes (`light`), câmera e projeção, trocar de vista e fazer pick. Cada
    mudança regrava `output/interativo.png`. A lógica (`execute`) é separada da entrada e saída,
    por isso tem teste (`tests/test_console.cpp`).
  - **Janela** (`src/gui_main.cpp`, `./build/coffee_gui [tamanho]`): GLUT exibe a imagem. Ela
    pode ser aumentada (arrastando a borda ou com `coffee_gui 900`), e a cena é renderizada de
    novo no tamanho novo.
    - Clique do mouse: pick.
    - `1`–`8`: vistas.
    - `+`/`-`: zoom.
    - `p`/`o`/`b`: perspectiva, ortográfica e oblíqua.
    - Setas e PgUp/PgDn: movem o objeto selecionado.
    - `r`/`R`: giram o objeto selecionado.
    - O terminal continua aceitando os comandos ao mesmo tempo (leitura não bloqueante com `select`).
  - **Desfazer** (`undo`): a cena é copiada (`Scene::clone`) antes de cada comando que a muda.

## 6. Imagem por ray casting
`render()` (`src/render/Renderer.cpp`) lança um raio por pixel, encontra o objeto mais
próximo e chama `shade()`. A imagem padrão tem 500×500 (`--size` muda).

A saída é PNG, gravada por `Image::writePng` à mão: zlib em blocos *stored* + CRC32 + Adler-32.
Se o arquivo terminar em `.ppm`, a saída é PPM.

## Testes
São 16 executáveis em `tests/`, rodados com `ctest`:
- matemática, transformações e geometria;
- leitura de PNG, zlib e OBJ, e textura;
- cena, câmera, vistas, sombras e luzes;
- pick e terminal.
