# Planejamento do projeto

Documento de apoio ao [README](../README.md): estrutura do código, fluxo de trabalho, requisitos da disciplina e roadmap.

## Estrutura do repositório

```
.
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── math/        # Vec3 (Mat4 e quatérnios a implementar)
│   ├── geometry/    # Ray, Shape, Sphere, Cylinder, Cone, TriangleMesh
│   ├── scene/       # Material, Scene, CoffeeShop (montagem da cafeteria)
│   ├── transform/   # translação, rotações, escala, cisalhamento, espelho
│   ├── camera/      # Camera (Eye/At/Up, distância focal, janela)
│   ├── lighting/    # fontes de luz
│   ├── render/      # Renderer (ray casting) e Shading (Phong + sombras)
│   ├── io/          # Image (escrita PPM); leitura de malhas/texturas a implementar
│   └── ui/          # pick e interface gráfica
├── assets/          # texturas e malhas
├── docs/            # planejamento, relatório e imagens (docs/imagens)
├── output/          # imagens renderizadas (ignoradas pelo git)
└── tests/           # testes automatizados (ctest)
```

Detalhes de cada pasta em [`src/README.md`](../src/README.md).

### Diagrama de classes

![Diagrama de classes UML do motor](imagens/arquitetura.png)

Fonte do diagrama: [`arquitetura.dot`](arquitetura.dot).

## Fluxo de trabalho em equipe

- Cada pessoa é dona de uma área e mexe principalmente nas suas pastas, para evitar conflitos.
- Nunca commitar direto na `main`: criar branch `feature/<area>-<descricao>`, abrir Pull Request e pedir revisão de pelo menos uma pessoa.
- Commits pequenos e frequentes; `git pull --rebase origin main` antes de dar push.
- Interfaces compartilhadas (`Vec3`, `Ray`, `Shape`, `Material`, `Camera`) já existem; alterações nelas devem ser combinadas com a equipe.

| Pessoa | Área sugerida | Pastas principais |
|--------|---------------|-------------------|
| **A** | Núcleo matemático e geometria: matrizes, quatérnios, transformações, interseções | `math/`, `transform/`, `geometry/` |
| **B** | Renderização: câmera, projeções, luzes, materiais, sombras, imagem | `camera/`, `lighting/`, `render/`, `io/` |
| **C** | Cena e interação: cafeteria, texturas, malhas, pick, interface gráfica, relatório | `scene/`, `ui/`, `assets/`, `docs/` |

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

## Roadmap

Marque `[x]` ao concluir. Responsável sugerido entre parênteses (A/B/C). As fases estão em ordem de dependência: cada uma assume a anterior pronta.

### Fase 1: Base (concluída)
- [x] Estrutura do repositório e CMake
- [x] Interfaces compartilhadas: Vec3, Ray, Shape, HitRecord, Material, Camera, PointLight
- [x] Saída da imagem em PPM em `output/`
- [x] Esfera, cilindro (com tampas), cone (com base) e malha de triângulos (interseção)
- [x] Câmera em perspectiva com Eye/At/Up, distância focal e janela
- [x] Luz ambiente, luz pontual, modelo de Phong e sombras por raio de sombra
- [x] Cena base: sala, balcão, máquina de café, banquetas, mesa, luminária e xícaras
- [x] Imagem 500x500 por ray casting
- [x] 8 materiais distintos
- [x] Todos os vértices da cena no primeiro octante
- [x] Testes automatizados (interseções, câmera, raio de sombra) com `ctest`
- [x] Imagem de referência do cenário final em `docs/imagens/`

### Fase 2: Transformações (A)
- [ ] Mat4 e Vec4 (coordenadas homogêneas) em `math/`
- [ ] Translação e escala
- [ ] Rotação em torno de x, y e z
- [ ] Rotação em torno de eixo arbitrário (quatérnios **ou** mudança de sistema de coordenadas)
- [ ] Aplicar transformações às formas (cilindro e cone com orientação livre; instanciar objetos transformados)
- [ ] Cisalhamento (+0.5)
- [ ] Espelho em relação a plano arbitrário (+0.5)

### Fase 3: Texturas e malhas (A, C)
- [ ] Leitura de imagem (PPM ou PNG) em `io/`
- [ ] Coordenadas UV nas formas e mapeamento de textura (kd vindo da textura)
- [ ] Aplicar pelo menos uma textura (piso de madeira ou azulejo, por exemplo)
- [ ] Leitura de malha externa (OBJ) em `io/`
- [ ] Modelar objetos com malha (cadeira, xícara com alça, etc.)
- [ ] Acelerar interseção de malhas grandes (caixa envolvente por objeto)

### Fase 4: Luzes e câmera (B)
- [ ] Luz direcional (+0.5), por exemplo luz de janela
- [ ] Luz spot (+1.0), por exemplo sobre o balcão
- [ ] Zoom in e zoom out alterando a janela e a distância focal
- [ ] Demonstrações de perspectiva com 1, 2 e 3 pontos de fuga (+0.5 cada)
- [ ] Projeção ortográfica (+0.5)
- [ ] Projeção oblíqua (+0.5)

### Fase 5: Cena completa (C)
- [ ] Ampliar a cafeteria: cadeiras, mais mesas, prateleiras, quadros, vitrine de doces, xícaras com café
- [ ] Revisar coerência temática e posição dos objetos
- [ ] Reconferir primeiro octante para todos os vértices após transformações
- [ ] Ler a descrição da cena de um arquivo de configuração (criar a pasta `scenes/` nesse momento) em vez de código

### Fase 6: Interatividade (C)
- [ ] Função de pick: dado um pixel, identificar e informar o objeto atingido
- [ ] Interface gráfica (+0.5 a 1.0) para mudar câmera, luzes e selecionar objetos
- [ ] Re-renderização após mudanças na interface

### Fase 7: Entrega (todos)
- [ ] Imagem final por ray casting com pelo menos 500x500 pixels
- [ ] Refinamento visual: criatividade e beleza (+1.0)
- [ ] Ampliar os testes para transformações, texturas e projeções
- [ ] Prints das demonstrações (projeções, luzes, transformações) em `docs/`
- [ ] Relatório
- [ ] Roteiro e ensaio da apresentação
