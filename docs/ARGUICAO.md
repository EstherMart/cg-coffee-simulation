# Guia para a arguição

Material de estudo e de contexto para prompts futuros, por exemplo: *"com base em
docs/ARGUICAO.md e docs/REQUISITOS.md, me faça 10 perguntas de arguição sobre sombras"*.

- [`REQUISITOS.md`](REQUISITOS.md): **onde** está cada requisito.
- Este arquivo: **por que** cada escolha foi feita, as **fórmulas** e as **perguntas prováveis**.

## 1. Visão geral em 30 segundos
O ray casting é feito à mão em C++17. Para cada pixel:
1. `Camera::rayThrough` gera o raio primário.
2. `Scene::closestHit` testa todos os objetos (descartando pela caixa envolvente) e pega o `t` mínimo.
3. `shade()` aplica Phong: ambiente + soma, para cada luz, de difusa e especular, mas só se o raio de sombra não estiver bloqueado.
4. A cor vai para a `Image`, gravada em PNG pelo nosso próprio encoder.

Não usamos nenhuma biblioteca gráfica. A janela opcional usa OpenGL só para exibir os pixels prontos.

Fluxo dos arquivos: `main.cpp` → `buildCoffeeShop()` (cena) → `findView()` (câmera) → `render()` → `writePng()`.

### Estrutura do repositório
| Pasta / arquivo | Conteúdo |
|-----------------|----------|
| `src/main.cpp` | executável `coffee`: imagem de uma vista, lista de vistas, terminal interativo |
| `src/gui_main.cpp` | executável `coffee_gui` (opcional, GLUT): exibe a imagem, pick com o mouse |
| `src/math/` | Vec3, Vec4, Mat4 (coordenadas homogêneas), Quaternion |
| `src/geometry/` | Ray, HitRecord, Shape, AABB, Sphere, Cylinder, Cone, TriangleMesh, Similarity |
| `src/transform/` | translate, scale, rotateX/Y/Z, rotateAround, shear, mirror |
| `src/camera/` | Camera: Eye/At/Up, d, janela, projeções e zoom |
| `src/lighting/` | PointLight, DirectionalLight, SpotLight |
| `src/render/` | Renderer (um raio por pixel) e Shading (Phong + sombras + textura) |
| `src/scene/` | Material, Texture, Scene, CoffeeShop (a cafeteria), Views (câmeras prontas) |
| `src/io/` | Image (PNG/PPM), Zlib (inflate), ObjLoader |
| `src/ui/` | Pick e Console (comandos do terminal) |
| `assets/` | textura do piso e cadeira em OBJ |
| `demos/arguicao.txt` | roteiro de comandos para a apresentação |
| `tests/` | testes automatizados (`ctest`) |

## 2. Fórmulas que podem ser cobradas

### Raio e câmera
- Raio: `P(t) = O + t·d`, com `t > 0`.
- Base da câmera: `w = (eye - at)/|eye - at|`, `u = (up × w)/|up × w|`, `v = w × u`.
- Perspectiva: `d_raio = normalize(u·x + v·y - w·dist)`, onde `(x, y)` é o centro do pixel na janela.

### Interseções
- **Esfera:** `|O + t d - C|² = r²` vira `t²(d·d) + 2t(d·(O-C)) + |O-C|² - r² = 0`.
  Ficamos com a menor raiz `t > tMin`.
- **Cilindro (eixo unitário `a`):** usamos as componentes perpendiculares ao eixo,
  `d⊥ = d - (d·a)a` e `Δ⊥ = (O-B) - ((O-B)·a)a`. A lateral é `|Δ⊥ + t d⊥|² = r²`. Aceitamos o
  ponto só se a altura `s = (P-B)·a` estiver em `[0, h]`. As tampas são planos + teste `|q| ≤ r`.
- **Cone:** mesma ideia do cilindro, com raio variando linearmente até o ápice, mais o disco da base.
- **Triângulo (Möller-Trumbore):**
  - `e1 = v1 - v0`, `e2 = v2 - v0`, `p = d × e2`, `det = e1·p`;
  - `b1 = (s·p)/det`, `b2 = (d·q)/det`, `t = (e2·q)/det`, com `s = O - v0` e `q = s × e1`;
  - há interseção se `b1, b2 ≥ 0` e `b1 + b2 ≤ 1`.
- **Caixa envolvente (slabs):** para cada eixo, calculamos `t0, t1` dos dois planos. O raio
  cruza a caixa se `max(t0) ≤ min(t1)`. É só uma otimização e nunca pode dar falso negativo.

### Iluminação (Phong)
`I = ka⊙Ia + Σ_luzes [ kd⊙IL·max(0, n·l) + ks⊙IL·max(0, r·v)^brilho ]`, onde:
- `l` é a direção do ponto para a luz;
- `r = reflect(-l, n)`;
- `v` é a direção do ponto para o observador;
- `⊙` é o produto componente a componente.

Cada luz muda só `l`, a distância e `IL`:
- **pontual:** `l = normalize(Pluz - P)`;
- **direcional:** `l = -normalize(direção)`, com distância infinita;
- **spot:** como a pontual, mas `IL` é multiplicado por `(cos θ)^expoente`, com
  `cos θ = dir_spot · (P - Pluz)/|...|`. Se `θ > corte`, a contribuição é zero.

### Sombra
- Raio de sombra: `O' = P + n·ε` (com `ε = 1e-4`), na direção `l`.
- A luz é bloqueada se algum objeto for atingido com `t < distância até a luz`.
- O `ε` evita a "acne" (o ponto sombreando a si mesmo).

### Transformações (coordenadas homogêneas, vetores-coluna)
- Translação `T`: identidade com `(dx, dy, dz)` na 4ª coluna. Vetores (`w = 0`) não se movem.
- Escala `S = diag(sx, sy, sz, 1)`. Rotações `Rx`, `Ry` e `Rz` seguem a regra da mão direita.
- **Composição:** `M = T·R·S` aplica primeiro S, depois R, depois T. Para girar em torno de um
  pivô: `T(p)·R·T(-p)`.
- **Quatérnio** para girar θ em torno do eixo unitário `u`: `q = (cos θ/2, sen θ/2·u)`.
  - Aplicar no ponto: `p' = q·(0,p)·q*`.
  - Matriz equivalente (`Quaternion::toMat4`):
    `[[1-2(y²+z²), 2(xy-wz), 2(xz+wy)], [2(xy+wz), 1-2(x²+z²), 2(yz-wx)], [2(xz-wy), 2(yz+wx), 1-2(x²+y²)]]`.
- **Cisalhamento** `shearAB(k)`: `A' = A + k·B`. O determinante é 1, então preserva volume.
- **Espelho** no plano (ponto `Q`, normal unitária `n`): `p' = p - 2((p-Q)·n)n`.
  - Parte linear: `I - 2nnᵀ` (Householder). O determinante é -1.
  - Em malhas, invertemos a ordem dos vértices de cada face para a normal continuar para fora.

### Projeções
- **Ortográfica:** origem `eye + u·x + v·y` e direção `-w`, a mesma para todos os pixels.
- **Oblíqua:** mesma origem, direção `-w - f(cos α·u + sen α·v)`. Com `f = 1` é a cavaleira; com `f = 0.5`, a gabinete.
- **Zoom:** a janela é multiplicada por `f`, mantendo o centro. `f < 1` é zoom in. É equivalente a aumentar `d`.
- **Pontos de fuga:** retas paralelas a um eixo convergem quando esse eixo **não** é paralelo ao
  plano da janela.
  - `fuga1`: olhar paralelo a z, então só z converge.
  - `fuga2`: girado em y com olhar horizontal, então x e z convergem.
  - `fuga3`: girado e inclinado, então x, y e z convergem.

### Textura
- UV por forma:
  - esfera: `u = ângulo/2π`, `v = 0.5 + asen(n_y)/π`;
  - cilindro e cone: ângulo e altura;
  - malha: baricêntrica.
- Amostragem bilinear com repetição.
- O PNG é lido à mão: blocos com CRC, inflate (Deflate com códigos Huffman fixos e dinâmicos) e
  os 5 filtros (None, Sub, Up, Average, Paeth).

## 3. Decisões de projeto (e por quê)

| Decisão | Motivo | Alternativa descartada |
|---------|--------|------------------------|
| Ray casting (um raio por pixel, sem reflexão recursiva) | é o que o requisito pede e mantém o render em ~0.2 s | ray tracing recursivo (mais caro, não exigido) |
| Caixa envolvente (AABB) por objeto | descarta a maioria dos objetos sem testar triângulos | BVH (mais complexa, desnecessária para ~80 objetos) |
| Esfera, cilindro e cone só aceitam semelhanças | cisalhamento ou escala não uniforme não geram mais o mesmo tipo de forma analítica | transformar o raio pela inversa (complica as normais e a explicação) |
| `canTransform()` + `TransformResult` em vez de exceção | recusar cisalhar uma esfera é um caso esperado, não um erro | `try/catch` como controle de fluxo |
| Três structs de luz separadas | três tipos fixos ficam mais simples de explicar; uma única função `lightContribution` evita duplicar a conta | hierarquia `Light` virtual |
| Projeção como `enum` em `Camera` | só muda a origem e a direção do raio; o resto do pipeline é igual | uma classe de câmera por projeção |
| `castsShadow = false` no céu da janela | o quadrilátero do céu bloquearia o sol | furar a parede sem céu (a janela ficaria preta) |
| Spot sem atenuação por distância | igual à pontual que já existia; menos parâmetros | `1/(a + b·d + c·d²)` (fácil de acrescentar) |
| PNG gravado em blocos *stored* | é válido em qualquer visualizador sem implementar compressão | Deflate com Huffman na escrita |
| OpenGL só para exibir | o requisito pede o render à mão; a janela é só interface | renderizar com OpenGL (contraria o requisito) |

## 4. Perguntas prováveis (com resposta curta)

1. **Onde a sombra é calculada?** Em `lightContribution()` (`src/render/Shading.cpp`), via `Scene::isOccluded`.
2. **Por que somar `n·ε` na origem do raio de sombra?** Por erro numérico, o raio voltaria a
   atingir a própria superfície em `t ≈ 0` e o ponto ficaria sombreado (shadow acne).
3. **Qual a diferença entre a luz direcional e a pontual?** A direcional não tem posição: tem a
   mesma direção em todo ponto e distância infinita para a sombra.
4. **Como o spot decide se ilumina?** Compara `cos θ` com `cos(corte)`. Dentro do cone, multiplica por `(cos θ)^expoente`.
5. **Por que a esfera recusa cisalhamento?** Porque o resultado seria um elipsoide inclinado, que
   não é mais uma esfera. Só a malha aceita, já que transforma os vértices.
6. **Como girar em torno de um eixo que não passa pela origem?** Com `T(pivô)·R·T(-pivô)`.
   `rotateAround` faz isso com quatérnio.
7. **Por que o espelho reordena as faces da malha?** Porque o determinante é -1: o espelho
   inverte a orientação, e a normal calculada por `e1 × e2` passaria a apontar para dentro.
8. **Ortográfica x perspectiva no código?** Só `rayThrough` muda. Na ortográfica todos os raios
   são paralelos (direção `-w`) e a origem percorre a janela.
9. **Como você faz zoom?** Diminuindo a janela (`zoom 0.5`) ou aumentando `d` (`camera d 2`).
   Os dois reduzem o campo de visão.
10. **Como mostrar 2 pontos de fuga?** Girar a câmera em torno de y mantendo o olhar horizontal e o up vertical (`view fuga2`).
11. **Como funciona o pick?** Lança exatamente o raio primário do pixel e devolve o objeto do
    `closestHit`, com ponto e distância.
12. **Onde a textura entra no Phong?** Ela substitui `kd` no ponto, e `ka` é multiplicado por ela.
13. **Como garantem o primeiro octante?** As coordenadas da sala começam em 0.1. Um teste confere
    a caixa de todos os objetos, e o terminal avisa se uma transformação tirar algo do octante.
14. **O que a caixa envolvente muda no resultado?** Nada: ela só evita testes caros. O teste
    `sceneResultsMatchWithBoxCulling` compara os resultados com e sem ela.
15. **Por que o céu tem `ka > 1`?** É um truque para ele parecer emissivo só com a luz ambiente.
    Não é um modelo físico.

## 5. Roteiro de demonstração ao vivo
```bash
cmake -S . -B build && cmake --build build      # compila coffee, coffee_gui (se houver GLUT) e testes
./build/coffee --list-views                      # vistas prontas
./build/coffee --view fuga2 --out output/fuga2.png
./build/coffee --interactive < demos/arguicao.txt  # transformações, pick, zoom e projeções
./build/coffee --interactive                     # modo livre (help mostra os comandos)
./build/coffee_gui                               # janela: clique = pick, 1-8 = vistas
```

Exemplos no terminal interativo:
```
> translate stool_1 0.4 0 0        # translação do grupo stool_1_* (perna + assento)
> rotate grinder_1 y 45            # rotação em y em torno do centro do moedor
> rotate table2_cup axis 1 1 0 30  # eixo arbitrário (quatérnio)
> scale sugar_bowl 1.5             # escala uniforme em torno da base
> shear coffee_bag_2 xy 0.4        # cisalhamento (só malha)
> mirror stool_2 3.6 0 0 1 0 0     # espelho no plano x = 3.6
> pick 250 250                     # objeto no centro da imagem
> zoom 0.5 / zoom 2                # zoom in / zoom out
> projection ortho / view obliqua
```

## 6. Como pedir ajuda em prompts futuros
- *"Leia docs/REQUISITOS.md e docs/ARGUICAO.md e simule uma arguição sobre transformações, com 8 perguntas e correção."*
- *"Explique linha a linha `Camera::rayThrough` em src/camera/Camera.cpp como se eu fosse apresentar."*
- *"Monte um roteiro de 5 minutos de apresentação usando demos/arguicao.txt."*
- *"Quais perguntas difíceis o professor pode fazer sobre a interseção com o cone (src/geometry/Cone.cpp)?"*
