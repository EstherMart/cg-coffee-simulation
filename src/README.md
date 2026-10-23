# Estrutura de `src/`

| Pasta | Conteúdo previsto |
|-------|-------------------|
| `math/` | Vec3 (pronto); Vec4, Mat4, quatérnios |
| `geometry/` | Ray, Shape, HitRecord, Sphere, Cylinder, Cone, TriangleMesh (pronto) |
| `scene/` | Material, Scene, CoffeeShop (pronto); texturas |
| `transform/` | Translação, rotação (eixos e arbitrária), escala, cisalhamento, espelho |
| `camera/` | Camera em perspectiva (pronto); outras projeções |
| `lighting/` | PointLight (pronto); spot, direcional |
| `render/` | Renderer (ray casting) e Shading (Phong + sombras) |
| `io/` | Image com saída PPM (pronto); leitura de malhas/texturas |
| `ui/` | Pick (seleção de objeto) e interface gráfica |

Regra: cada pasta é de uma área; arquivos novos entram em `src/<área>/` e o CMake os encontra sozinho.
