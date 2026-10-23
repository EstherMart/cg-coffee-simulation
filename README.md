# cg-coffee-simulation

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-%E2%89%A53.16-064F8C?logo=cmake&logoColor=white)
![Sem dependências](https://img.shields.io/badge/depend%C3%AAncias-nenhuma-success)

Cafeteria 3D renderizada por **ray casting** em **C++17**, escrita do zero, sem bibliotecas gráficas.

> **Disciplina:** Computação Gráfica I
> **Instituição:** Universidade Federal do Ceará (UFC)
> **Professor(a):** Creto Augusto Vidal
> **Semestre:** 2026.2

![Cafeteria renderizada por ray casting](docs/imagens/coffee-base.png)

_Renderização atual do motor (500x500)._ Imagem de referência do cenário final em [`docs/imagens/cafeteria-referencia.png`](docs/imagens/cafeteria-referencia.png).

---

## Sobre o projeto

Cada pixel da imagem dispara um raio a partir da câmera. O objeto mais próximo atingido é sombreado pelo modelo de Phong, e um raio de sombra é lançado até cada luz para decidir se ela ilumina o ponto.

O cenário é uma cafeteria com balcão de mármore, máquina de café, banquetas, mesa com luminária pendente e xícaras, montada com esferas, cilindros, cones e malhas de triângulos. O motor é uma biblioteca pequena e legível, com cada área em uma pasta própria.

## Funcionalidades implementadas

### Núcleo e geometria
- **Vec3**: operações vetoriais, produto escalar e vetorial, reflexão.
- **Ray** e **HitRecord**: raio e resultado de interseção.
- **Esfera**, **cilindro** (com tampas) e **cone** (com base): interseção analítica.
- **Malha de triângulos**: interseção de Möller-Trumbore, com fábricas de caixa e quadrilátero.

### Iluminação e materiais
- **Material** com coeficientes Ka, Kd, Ks e brilho (8 materiais na cena).
- **Luz ambiente** e **luz pontual**.
- **Modelo de Phong**: componentes ambiente, difusa e especular.
- **Sombras** por raio de sombra.

### Câmera e imagem
- **Câmera em perspectiva** com Eye, At, Up, distância focal e janela (xmin, xmax, ymin, ymax).
- **Imagem 500x500** gravada em PPM.

### Qualidade
- **Testes automatizados** das interseções, da câmera e dos raios de sombra, executados com `ctest`.

## Como compilar e rodar

### Pré-requisitos
- `g++` com suporte a C++17
- `cmake` >= 3.16

### Passo a passo (Linux/Mac)

```bash
# 1. Clonar
git clone https://github.com/<usuario>/cg-coffee-simulation.git
cd cg-coffee-simulation

# 2. Compilar
mkdir build && cd build
cmake ..
make

# 3. Rodar os testes (opcional)
ctest --output-on-failure
cd ..

# 4. Gerar a imagem (a partir da raiz do repositório)
./build/coffee
```

A imagem é gravada em `output/coffee.ppm`. Para converter para PNG: `convert output/coffee.ppm output/coffee.png` (ImageMagick).

## Documentação

- [`docs/PLANEJAMENTO.md`](docs/PLANEJAMENTO.md): estrutura do código, requisitos da disciplina e roadmap.
- [`src/README.md`](src/README.md): conteúdo de cada pasta do código.
