<h1 align="center">☕ cg-coffee-simulation</h1>

<p align="center">
  Uma cafeteria 3D renderizada por <b>ray casting</b>, escrita do zero em <b>C++17</b>, sem bibliotecas gráficas.
</p>

<p align="center">
  <img alt="C++17" src="https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white">
  <img alt="CMake" src="https://img.shields.io/badge/CMake-%E2%89%A53.16-064F8C?logo=cmake&logoColor=white">
  <img alt="Sem dependências" src="https://img.shields.io/badge/depend%C3%AAncias-nenhuma-success">
  <img alt="Testes" src="https://img.shields.io/badge/testes-ctest-brightgreen">
  <img alt="Status" src="https://img.shields.io/badge/status-em%20desenvolvimento-orange">
</p>

<p align="center">
  <img src="docs/imagens/coffee-base.png" alt="Cafeteria renderizada por ray casting" width="480">
</p>

<p align="center"><i>Renderização atual do motor (500x500).</i></p>

---

## 📖 Sobre o projeto

Trabalho final de Computação Gráfica I: um cenário de **cafeteria** com balcão de mármore, máquina de café, banquetas, mesas com luminárias pendentes e xícaras, montado com esferas, cilindros, cones e malhas de triângulos.

Cada pixel dispara um raio a partir da câmera. O objeto mais próximo atingido é sombreado pelo modelo de Phong, e um raio de sombra é lançado até cada luz para decidir se ela ilumina o ponto. Tudo é calculado na CPU, sem OpenGL, Raylib ou qualquer outra dependência.

## ✨ Funcionalidades implementadas

### 🔷 Núcleo e geometria
- **Vec3**: operações vetoriais, produto escalar e vetorial, reflexão.
- **Ray** e **HitRecord**: raio e resultado de interseção.
- **Esfera**, **cilindro** (com tampas) e **cone** (com base): interseção analítica.
- **Malha de triângulos**: interseção de Möller-Trumbore, com fábricas de caixa e quadrilátero.

### 💡 Iluminação e materiais
- **Material** com coeficientes Ka, Kd, Ks e brilho (8 materiais na cena).
- **Luz ambiente** e **luz pontual**.
- **Modelo de Phong**: componentes ambiente, difusa e especular.
- **Sombras** por raio de sombra.

### 🎥 Câmera e imagem
- **Câmera em perspectiva** com Eye, At, Up, distância focal e janela (xmin, xmax, ymin, ymax).
- **Imagem 500x500** gravada em PPM.

### ✅ Qualidade
- **Testes automatizados** das interseções, da câmera e dos raios de sombra, executados com `ctest`.

## 🛠️ Como compilar e rodar

### Pré-requisitos
- `g++` com suporte a C++17
- `cmake` >= 3.16

### Passo a passo (Linux/Mac)

```bash
# 1. Clonar
git clone https://github.com/EstherMart/cg-coffee-simulation.git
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

---

Roadmap, requisitos da disciplina e estrutura do código em [`docs/PLANEJAMENTO.md`](docs/PLANEJAMENTO.md).
