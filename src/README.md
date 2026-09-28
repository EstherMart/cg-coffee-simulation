# Estrutura de `src/`

| Pasta | Conteúdo previsto |
|-------|-------------------|
| `math/` | Vec3, Vec4, Mat4, quatérnios, utilitários |
| `geometry/` | Ray, Esfera, Cilindro, Cone, Malha (triângulos), interseções |
| `scene/` | Objetos da cena, materiais, texturas, montagem da cafeteria |
| `transform/` | Translação, rotação (eixos e arbitrária), escala, cisalhamento, espelho |
| `camera/` | Eye/At/Up, distância focal, janela (xmin..ymax), projeções |
| `lighting/` | Luzes: ambiente, pontual, spot, direcional; modelo de Phong |
| `render/` | Ray casting, sombras, geração da imagem (>= 500x500) |
| `io/` | Carregar malhas/texturas, salvar imagem (PPM/PNG) |
| `ui/` | Pick (seleção de objeto) e interface gráfica |

Regra: cada pasta é de uma área; arquivos novos entram em `src/<área>/` e o CMake os encontra sozinho.
