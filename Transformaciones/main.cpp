#include "raylib.h"
#include "raymath.h"
#include <cmath>
#include <cstdio>

// Ejes locales X (rojo), Y (verde), Z (azul)
static void DrawLocalAxes(Vector3 origin, float length) {
  DrawLine3D(origin, {origin.x + length, origin.y, origin.z}, RED);
  DrawLine3D(origin, {origin.x, origin.y + length, origin.z}, GREEN);
  DrawLine3D(origin, {origin.x, origin.y, origin.z + length}, BLUE);
}

// Etiqueta 2D proyectada desde una posicion 3D
static void DrawLabel3D(const char *text, Vector3 worldPos, Camera3D camera,
                        Color color) {
  Vector3 toPoint = Vector3Subtract(worldPos, camera.position);
  Vector3 camDir =
      Vector3Normalize(Vector3Subtract(camera.target, camera.position));
  if (Vector3DotProduct(toPoint, camDir) <= 0.0f)
    return;

  Vector2 screenPos = GetWorldToScreen(worldPos, camera);
  int fontSize = 18;
  int textWidth = MeasureText(text, fontSize);
  int x = static_cast<int>(screenPos.x) - textWidth / 2;
  int y = static_cast<int>(screenPos.y);

  DrawRectangle(x - 6, y - 3, textWidth + 12, fontSize + 6, Fade(WHITE, 0.90f));
  DrawRectangleLines(x - 6, y - 3, textWidth + 12, fontSize + 6,
                     Fade(GRAY, 0.45f));
  DrawText(text, x, y, fontSize, color);
}

int main() {
  const int screenWidth = 1280;
  const int screenHeight = 720;

  SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
  InitWindow(screenWidth, screenHeight, "Transformaciones 3D en Raylib (C++)");
  SetTargetFPS(60);

  // Configuracion de camara orbital controlada con el mouse
  float camYaw = 0.35f;
  float camPitch = 0.42f;
  float camDistance = 15.5f;
  Vector3 camTarget = {0.0f, 1.5f, 0.0f};

  Camera3D camera = {};
  camera.up = {0.0f, 1.0f, 0.0f};
  camera.fovy = 45.0f;
  camera.projection = CAMERA_PERSPECTIVE;

  // Figuras 3D simples
  Mesh meshCubo = GenMeshCube(1.4f, 1.4f, 1.4f);
  Model modTraslacion = LoadModelFromMesh(meshCubo);

  Mesh meshPrisma = GenMeshCube(1.8f, 0.9f, 0.6f);
  Model modRotacion = LoadModelFromMesh(meshPrisma);

  Mesh meshEsfera = GenMeshSphere(0.85f, 12, 16);
  Model modEscalamiento = LoadModelFromMesh(meshEsfera);

  Mesh meshToroide = GenMeshTorus(0.32f, 1.5f, 12, 24);
  Model modCombinada = LoadModelFromMesh(meshToroide);

  // Posiciones base
  const Vector3 baseTraslacion = {-6.0f, 1.5f, 0.0f};
  const Vector3 baseRotacion = {-2.0f, 1.5f, 0.0f};
  const Vector3 baseEscalamiento = {2.0f, 1.5f, 0.0f};
  const Vector3 baseCombinada = {6.0f, 1.5f, 0.0f};

  // Estado de las transformaciones
  bool autoAnim = true;
  float animTime = 0.0f;

  Vector3 traslacion = {0.0f, 0.0f, 0.0f};  // Desplazamiento (tx, ty, tz)
  Vector3 rotacionDeg = {0.0f, 0.0f, 0.0f}; // Angulos en grados (rx, ry, rz)
  Vector3 escala = {1.0f, 1.0f, 1.0f};      // Factores de escala (sx, sy, sz)

  while (!WindowShouldClose()) {
    float dt = GetFrameTime();

    // Controles generales
    if (IsKeyPressed(KEY_SPACE)) {
      autoAnim = !autoAnim;
    }
    if (IsKeyPressed(KEY_R)) {
      animTime = 0.0f;
      traslacion = {0.0f, 0.0f, 0.0f};
      rotacionDeg = {0.0f, 0.0f, 0.0f};
      escala = {1.0f, 1.0f, 1.0f};
      camYaw = 0.35f;
      camPitch = 0.42f;
      camDistance = 15.5f;
    }

    // Control de camara orbital (arrastrar mouse + rueda para zoom)
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
        IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
      Vector2 delta = GetMouseDelta();
      camYaw -= delta.x * 0.008f;
      camPitch += delta.y * 0.008f;
      camPitch = Clamp(camPitch, 0.08f, 1.45f);
    }
    camDistance -= GetMouseWheelMove() * 1.2f;
    camDistance = Clamp(camDistance, 5.0f, 30.0f);

    camera.target = camTarget;
    camera.position = {
        camTarget.x + camDistance * cosf(camPitch) * sinf(camYaw),
        camTarget.y + camDistance * sinf(camPitch),
        camTarget.z + camDistance * cosf(camPitch) * cosf(camYaw)};

    // Actualizacion de valores de transformacion
    if (autoAnim) {
      animTime += dt;

      // 1. Traslacion en X, Y y Z
      traslacion.x = 0.7f * sinf(animTime * 1.5f);
      traslacion.y = 0.9f * sinf(animTime * 2.0f);
      traslacion.z = 1.1f * cosf(animTime * 1.2f);

      // 2. Rotacion continua sobre X, Y y Z
      rotacionDeg.x = fmodf(animTime * 45.0f, 360.0f);
      rotacionDeg.y = fmodf(animTime * 75.0f, 360.0f);
      rotacionDeg.z = fmodf(animTime * 30.0f, 360.0f);

      // 3. Escalamiento
      escala.x = 1.0f + 0.45f * sinf(animTime * 2.0f);
      escala.y = 1.0f + 0.45f * cosf(animTime * 2.0f);
      escala.z = 1.0f + 0.35f * sinf(animTime * 1.5f);
    } else {
      // Modo manual con teclado
      float moveSpeed = 2.0f * dt;
      float rotSpeed = 90.0f * dt;
      float scaleSpeed = 0.9f * dt;

      // Traslacion
      if (IsKeyDown(KEY_RIGHT))
        traslacion.x += moveSpeed;
      if (IsKeyDown(KEY_LEFT))
        traslacion.x -= moveSpeed;
      if (IsKeyDown(KEY_UP))
        traslacion.y += moveSpeed;
      if (IsKeyDown(KEY_DOWN))
        traslacion.y -= moveSpeed;
      if (IsKeyDown(KEY_W))
        traslacion.z -= moveSpeed;
      if (IsKeyDown(KEY_S))
        traslacion.z += moveSpeed;

      // Rotacion
      if (IsKeyDown(KEY_A))
        rotacionDeg.y -= rotSpeed;
      if (IsKeyDown(KEY_D))
        rotacionDeg.y += rotSpeed;
      if (IsKeyDown(KEY_Q))
        rotacionDeg.z += rotSpeed;
      if (IsKeyDown(KEY_E))
        rotacionDeg.z -= rotSpeed;
      if (IsKeyDown(KEY_T))
        rotacionDeg.x += rotSpeed;
      if (IsKeyDown(KEY_G))
        rotacionDeg.x -= rotSpeed;

      // Escalamiento uniforme: Z / X
      if (IsKeyDown(KEY_X)) {
        escala.x += scaleSpeed;
        escala.y += scaleSpeed;
        escala.z += scaleSpeed;
      }
      if (IsKeyDown(KEY_Z)) {
        escala.x = fmaxf(0.2f, escala.x - scaleSpeed);
        escala.y = fmaxf(0.2f, escala.y - scaleSpeed);
        escala.z = fmaxf(0.2f, escala.z - scaleSpeed);
      }
    }

    // Construccion explicita de las matrices de transformacion (raymath.h)
    Matrix matTraslacion =
        MatrixTranslate(traslacion.x, traslacion.y, traslacion.z);
    Matrix matRotacion =
        MatrixRotateXYZ({rotacionDeg.x * DEG2RAD, rotacionDeg.y * DEG2RAD,
                         rotacionDeg.z * DEG2RAD});
    Matrix matEscalamiento = MatrixScale(escala.x, escala.y, escala.z);

    // Transformacion combinada: primero Escalar, luego Rotar, al final
    // Trasladar.
    Matrix matCombinada = MatrixMultiply(
        MatrixMultiply(matEscalamiento, matRotacion), matTraslacion);

    // Dibujo
    BeginDrawing();
    ClearBackground(Color{244, 246, 250, 255});

    BeginMode3D(camera);
    DrawGrid(20, 1.0f);

    // 1. Traslacion (Cubo)
    DrawLocalAxes(baseTraslacion, 1.6f);
    modTraslacion.transform = MatrixIdentity();
    DrawModelWires(modTraslacion, baseTraslacion, 1.0f, Fade(DARKGRAY, 0.35f));

    Vector3 posActualCubo = Vector3Add(baseTraslacion, traslacion);
    DrawLine3D(baseTraslacion, posActualCubo,
               Color{215, 115, 0, 255}); // Vector de traslacion

    modTraslacion.transform = matTraslacion;
    DrawModel(modTraslacion, baseTraslacion, 1.0f, Color{225, 70, 70, 255});
    DrawModelWires(modTraslacion, baseTraslacion, 1.0f, MAROON);

    // 2. Rotacion (Prisma rectangular)
    DrawLocalAxes(baseRotacion, 1.6f);
    modRotacion.transform = MatrixIdentity();
    DrawModelWires(modRotacion, baseRotacion, 1.0f, Fade(DARKGRAY, 0.35f));

    modRotacion.transform = matRotacion;
    DrawModel(modRotacion, baseRotacion, 1.0f, Color{55, 185, 95, 255});
    DrawModelWires(modRotacion, baseRotacion, 1.0f, DARKGREEN);

    // 3. Escalamiento (Esfera)
    DrawLocalAxes(baseEscalamiento, 1.6f);
    modEscalamiento.transform = MatrixIdentity();
    DrawModelWires(modEscalamiento, baseEscalamiento, 1.0f,
                   Fade(DARKGRAY, 0.35f));

    modEscalamiento.transform = matEscalamiento;
    DrawModel(modEscalamiento, baseEscalamiento, 1.0f,
              Color{55, 135, 230, 255});
    DrawModelWires(modEscalamiento, baseEscalamiento, 1.0f, DARKBLUE);

    // 4. COMBINADA: TRASLACION + ROTACION + ESCALAMIENTO (Toroide)
    DrawLocalAxes(baseCombinada, 1.6f);
    modCombinada.transform = MatrixIdentity();
    DrawModelWires(modCombinada, baseCombinada, 1.0f, Fade(DARKGRAY, 0.35f));

    modCombinada.transform = matCombinada;
    DrawModel(modCombinada, baseCombinada, 1.0f, Color{235, 170, 35, 255});
    DrawModelWires(modCombinada, baseCombinada, 1.0f, Color{165, 95, 0, 255});
    EndMode3D();

    // Etiquetas 3D
    DrawLabel3D("1. TRASLACION", {baseTraslacion.x, 3.9f, baseTraslacion.z},
                camera, Color{195, 45, 45, 255});
    DrawLabel3D("2. ROTACION", {baseRotacion.x, 3.9f, baseRotacion.z}, camera,
                Color{25, 135, 65, 255});
    DrawLabel3D("3. ESCALAMIENTO",
                {baseEscalamiento.x, 3.9f, baseEscalamiento.z}, camera,
                Color{30, 100, 195, 255});
    DrawLabel3D("4. COMBINADA", {baseCombinada.x, 3.9f, baseCombinada.z},
                camera, Color{185, 115, 10, 255});

    // Panel con valores en tiempo real
    DrawRectangle(16, 16, 420, 152, Fade(WHITE, 0.90f));
    DrawRectangleLines(16, 16, 420, 152, Fade(GRAY, 0.45f));
    DrawText("Transformaciones 3D en Raylib (C++)", 28, 26, 20,
             Color{30, 35, 45, 255});
    DrawText(autoAnim ? "Modo: AUTOMATICO [ESPACIO para modo manual]"
                      : "Modo: MANUAL [ESPACIO para automatico]",
             28, 52, 15,
             autoAnim ? Color{25, 135, 65, 255} : Color{190, 110, 10, 255});

    char buf[128];
    std::snprintf(buf, sizeof(buf), "Traslacion   : (%.2f, %.2f, %.2f)",
                  traslacion.x, traslacion.y, traslacion.z);
    DrawText(buf, 28, 80, 17, Color{195, 45, 45, 255});

    std::snprintf(buf, sizeof(buf), "Rotacion deg : (%.1f, %.1f, %.1f)",
                  rotacionDeg.x, rotacionDeg.y, rotacionDeg.z);
    DrawText(buf, 28, 104, 17, Color{25, 135, 65, 255});

    std::snprintf(buf, sizeof(buf), "Escalamiento : (%.2f, %.2f, %.2f)",
                  escala.x, escala.y, escala.z);
    DrawText(buf, 28, 128, 17, Color{30, 100, 195, 255});

    // Barra inferior de controles
    int h = GetScreenHeight();
    int w = GetScreenWidth();
    DrawRectangle(0, h - 42, w, 42, Fade(WHITE, 0.92f));
    DrawLine(0, h - 42, w, h - 42, Fade(GRAY, 0.35f));
    if (autoAnim) {
      DrawText("Mouse arrastrar: Orbitar camara  |  Rueda: Zoom  |  ESPACIO: "
               "Modo manual  |  R: Reiniciar",
               18, h - 29, 16, Color{55, 62, 75, 255});
    } else {
      DrawText("Trasladar: Flechas+W/S  |  Rotar: A/D, Q/E, T/G  |  Escalar: "
               "Z/X  |  ESPACIO: Auto  |  R: Reiniciar",
               18, h - 29, 16, Color{55, 62, 75, 255});
    }

    EndDrawing();
  }

  // Liberar memoria de modelos
  UnloadModel(modTraslacion);
  UnloadModel(modRotacion);
  UnloadModel(modEscalamiento);
  UnloadModel(modCombinada);

  CloseWindow();
  return 0;
}
