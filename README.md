# cg-coffee-simulation

Trabalho final da disciplina de **Computação Gráfica I**: cenário 3D de uma **cafeteria**, renderizado por **ray casting** em **C++**.

## Como compilar e executar

Requisitos: `g++` (C++17) e `cmake` >= 3.16.

```bash
mkdir build && cd build
cmake ..
make
./coffee
```

Novos `.cpp` em `src/` são incluídos automaticamente (rode `cmake ..` de novo). Imagens geradas vão para `output/` (ignoradas pelo git).

## Estrutura do repositório

```
.
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── math/        # Vec3, Mat4, quatérnios
│   ├── geometry/    # Ray, esfera, cilindro, cone, malha, interseções
│   ├── scene/       # objetos, materiais, texturas, montagem da cafeteria
│   ├── transform/   # translação, rotações, escala, cisalhamento, espelho
│   ├── camera/      # Eye/At/Up, distância focal, janela, projeções
│   ├── lighting/    # ambiente, pontual, spot, direcional, Phong
│   ├── render/      # ray casting, sombras, imagem
│   ├── io/          # leitura de malhas/texturas, escrita de imagem
│   └── ui/          # pick e interface gráfica
├── assets/
│   ├── textures/
│   └── meshes/
├── scenes/          # descrição/configuração de cenas
├── docs/            # relatório, diagramas, prints
├── output/          # imagens renderizadas
└── tests/
```

Detalhes de cada pasta em [`src/README.md`](src/README.md).

## Fluxo de trabalho em equipe (3 pessoas)

- Cada pessoa é dona de uma área (sugestão abaixo) e mexe principalmente nas suas pastas, para evitar conflitos.
- Nunca commitar direto na `main`: criar branch `feature/<area>-<descricao>`, abrir Pull Request e pedir revisão de pelo menos uma pessoa.
- Commits pequenos e frequentes; `git pull --rebase origin main` antes de dar push.
- Interfaces compartilhadas (`Vec3`, `Ray`, `Material`, `Camera`) devem ser combinadas cedo, para que todos possam trabalhar em paralelo.

| Pessoa | Área sugerida | Pastas principais |
|--------|---------------|-------------------|
| **A** | Núcleo matemático e geometria: vetores, matrizes, quatérnios, transformações, interseção com esfera/cilindro/cone/malha | `math/`, `transform/`, `geometry/` |
| **B** | Renderização: câmera, projeções, luzes, materiais, sombras, ray casting, imagem 500x500 | `camera/`, `lighting/`, `render/`, `io/` |
| **C** | Cena e interação: montagem da cafeteria, texturas, malhas, pick, interface gráfica, relatório | `scene/`, `ui/`, `assets/`, `docs/` |

> Nomes das pessoas: _preencher_.

## Requisitos da apresentação final

Legenda: **(Obr.)** obrigatório; **(+x)** pontuação extra.

### 1. Definição do cenário
- **1.1 Coerência temática (Obr.)**: o cenário deve ser coerente, não um amontoado aleatório de objetos.
- **1.2 Coordenadas do mundo (Obr.)**: todos os objetos no primeiro octante (x, y, z positivos em todos os vértices).
- **1.3 Objetos**
  - 1.3.1 Tipos (pelo menos um de cada) (Obr.): esfera, cilindro, cone, malha.
  - 1.3.2 Materiais (Obr.): pelo menos quatro distintos.
  - 1.3.3 Textura (Obr.): pelo menos uma aplicada.
- **1.4 Transformações**
  - 1.4.1 Translação (Obr.)
  - 1.4.2 Rotação: em torno de x, y ou z (Obr.); em torno de eixo arbitrário (Obr. um dos métodos: mudança de sistemas de coordenadas **ou** quatérnios)
  - 1.4.3 Escala (Obr.)
  - 1.4.4 Cisalhamento (+0.5)
  - 1.4.5 Espelho em relação a um plano arbitrário (+0.5)
- **1.5 Fontes luminosas**
  - 1.5.1 Pontual (Obr.)
  - 1.5.2 Spot (+1.0)
  - 1.5.3 Direcional (+0.5)
  - 1.5.4 Ambiente (Obr.)

### 2. Câmera
- **2.1 Especificação (Obr.)**: posição (Eye), direção de visada (At point), orientação em torno do eixo de visada (Up point).
- **2.2 Parâmetros adicionais (Obr.)**: distância focal (d); campo de visão (janela em coordenadas de câmera: xmin, xmax, ymin, ymax).

### 3. Projeções
- **3.1 Perspectiva (Obr.)**
  - 3.1.1 Alterar parâmetros da câmera para aumentar o campo de visão (zoom out) (Obr.) e diminuir (zoom in) (Obr.)
  - 3.1.2 Demonstrar o posicionamento da câmera para obter: um ponto de fuga (+0.5), dois pontos de fuga (+0.5), três ou mais pontos de fuga (+0.5)
- **3.2 Ortográfica (+0.5)**
- **3.3 Oblíqua (+0.5)**

### 4. Sombra (Obr.)

### 5. Interatividade
- **5.1 Função de pick (Obr.)**
- **5.2 Interface gráfica (bônus de 0.5 a 1.0)**

### 6. Imagem por ray casting (Obr.)
Pelo menos 500 x 500 pixels.

### 7. Bônus de criatividade e beleza (até 1.0)

## Lista de tarefas para a apresentação final

Marque `[x]` ao concluir. Responsável sugerido entre parênteses (A/B/C, ver tabela acima).

### Base do projeto
- [x] Estrutura do repositório e CMake
- [ ] Combinar interfaces compartilhadas (Vec3, Ray, Material, Camera, Light, Object) (A, B, C)
- [ ] Saída da imagem em arquivo (PPM/PNG) em `output/` (B)

### Objetos e cena
- [ ] Esfera: interseção raio-esfera (A)
- [ ] Cilindro: interseção raio-cilindro (com tampas) (A)
- [ ] Cone: interseção raio-cone (com base) (A)
- [ ] Malha de triângulos: interseção raio-triângulo e leitura/criação de malha (A, C)
- [ ] Pelo menos 4 materiais distintos (Ka, Kd, Ks, brilho) (B, C)
- [ ] Pelo menos 1 textura aplicada (leitura de imagem e mapeamento UV) (C)
- [ ] Montar a cafeteria com coerência temática (balcão, mesas, cadeiras, xícaras, máquina de café, luminárias etc.) (C)
- [ ] Conferir que todos os vértices estão no primeiro octante (x, y, z > 0) (C)

### Transformações
- [ ] Matrizes 4x4 e translação (A)
- [ ] Rotação em torno de x, y e z (A)
- [ ] Rotação em torno de eixo arbitrário (quatérnios **ou** mudança de sistema de coordenadas) (A)
- [ ] Escala (A)
- [ ] Cisalhamento (+0.5) (A)
- [ ] Espelho em relação a plano arbitrário (+0.5) (A)

### Luzes e sombra
- [ ] Luz ambiente (B)
- [ ] Luz pontual (B)
- [ ] Luz spot (+1.0) (B)
- [ ] Luz direcional (+0.5) (B)
- [ ] Modelo de iluminação (difusa + especular) (B)
- [ ] Sombras via raio de sombra (B)

### Câmera e projeções
- [ ] Câmera com Eye, At e Up (B)
- [ ] Distância focal d e janela xmin/xmax/ymin/ymax ajustáveis (B)
- [ ] Projeção em perspectiva (B)
- [ ] Zoom in e zoom out alterando o campo de visão (B)
- [ ] Demonstração de perspectiva com 1 ponto de fuga (+0.5) (B)
- [ ] Demonstração de perspectiva com 2 pontos de fuga (+0.5) (B)
- [ ] Demonstração de perspectiva com 3 ou mais pontos de fuga (+0.5) (B)
- [ ] Projeção ortográfica (+0.5) (B)
- [ ] Projeção oblíqua (+0.5) (B)

### Interatividade
- [ ] Função de pick: clicar/indicar pixel e identificar o objeto atingido (C)
- [ ] Interface gráfica (+0.5 a 1.0) para mudar câmera, luzes e selecionar objetos (C)

### Entrega
- [ ] Imagem final por ray casting com pelo menos 500x500 pixels (B)
- [ ] Refinamento visual: criatividade e beleza (+1.0) (todos)
- [ ] Prints/imagens das demonstrações (projeções, luzes, transformações) em `docs/` (todos)
- [ ] Roteiro e ensaio da apresentação (todos)
