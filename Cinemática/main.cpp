#include "raylib.h"
#include "raymath.h"
#include <cmath>
#include <cstdio>

// Modos de easing
enum EasingMode {
  EASING_IN_OUT_CUBIC = 0,
  EASING_IN_OUT_SINE,
  EASING_IN_OUT_BACK,
  EASING_OUT_BOUNCE,
  EASING_LINEAR,
  EASING_COUNT
};

// fmodf: devuelve [0, periodo)
static float WrapFmod(float value, float period) {
  float r = std::fmod(value, period);
  return (r < 0.0f) ? (r + period) : r;
}

// Funciones de easing para t en [0, 1]
static float EaseInOutCubic(float t) {
  if (t < 0.5f) {
    return 4.0f * t * t * t;
  }
  float k = -2.0f * t + 2.0f;
  return 1.0f - (k * k * k) * 0.5f;
}

static float EaseInOutSine(float t) {
  return -(std::cos(PI * t) - 1.0f) * 0.5f;
}

static float EaseInOutBack(float t) {
  const float c1 = 1.70158f;
  const float c2 = c1 * 1.525f;
  if (t < 0.5f) {
    float x = 2.0f * t;
    return (x * x * ((c2 + 1.0f) * x - c2)) * 0.5f;
  }
  float x = 2.0f * t - 2.0f;
  return (x * x * ((c2 + 1.0f) * x + c2) + 2.0f) * 0.5f;
}

static float EaseOutBounce(float t) {
  const float n1 = 7.5625f;
  const float d1 = 2.75f;
  if (t < 1.0f / d1) {
    return n1 * t * t;
  } else if (t < 2.0f / d1) {
    t -= 1.5f / d1;
    return n1 * t * t + 0.75f;
  } else if (t < 2.5f / d1) {
    t -= 2.25f / d1;
    return n1 * t * t + 0.9375f;
  }
  t -= 2.625f / d1;
  return n1 * t * t + 0.984375f;
}

static float ApplyEasing(float t, EasingMode mode) {
  t = Clamp(t, 0.0f, 1.0f);
  switch (mode) {
  case EASING_IN_OUT_CUBIC:
    return EaseInOutCubic(t);
  case EASING_IN_OUT_SINE:
    return EaseInOutSine(t);
  case EASING_IN_OUT_BACK:
    return EaseInOutBack(t);
  case EASING_OUT_BOUNCE:
    return EaseOutBounce(t);
  case EASING_LINEAR:
  default:
    return t;
  }
}

static const char *GetEasingName(EasingMode mode) {
  switch (mode) {
  case EASING_IN_OUT_CUBIC:
    return "EaseInOutCubic";
  case EASING_IN_OUT_SINE:
    return "EaseInOutSine";
  case EASING_IN_OUT_BACK:
    return "EaseInOutBack";
  case EASING_OUT_BOUNCE:
    return "EaseOutBounce";
  case EASING_LINEAR:
    return "Lineal (sin easing)";
  default:
    return "Desconocido";
  }
}

// Ejes locales X (rojo), Y (verde), Z (azul)
static void DrawLocalAxes(Vector3 origin, float length) {
  DrawLine3D(origin, {origin.x + length, origin.y, origin.z}, RED);
  DrawLine3D(origin, {origin.x, origin.y + length, origin.z}, GREEN);
  DrawLine3D(origin, {origin.x, origin.y, origin.z + length}, BLUE);
}

// Anillo de trayectoria orbital
static void DrawOrbitRing(Vector3 center, float radius, int segments,
                          Color color) {
  float step = (2.0f * PI) / static_cast<float>(segments);
  for (int i = 0; i < segments; ++i) {
    float a0 = static_cast<float>(i) * step;
    float a1 = static_cast<float>(i + 1) * step;
    Vector3 p0 = {center.x + radius * std::cos(a0), center.y,
                  center.z + radius * std::sin(a0)};
    Vector3 p1 = {center.x + radius * std::cos(a1), center.y,
                  center.z + radius * std::sin(a1)};
    DrawLine3D(p0, p1, color);
  }
}

// Etiqueta 2D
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

// Grafica 2D
static void DrawEasingGraph(int x, int y, int width, int height,
                            EasingMode mode, float uLin, float eLin, float uOsc,
                            float eOsc, float uOrb, float eOrb) {
  DrawRectangle(x, y, width, height, Fade(WHITE, 0.90f));
  DrawRectangleLines(x, y, width, height, Fade(GRAY, 0.45f));
  DrawText("Curva Easing e(u)", x + 12, y + 10, 16, Color{30, 35, 45, 255});

  int padLeft = 20;
  int padRight = 16;
  int padTop = 38;
  int padBottom = 26;

  float gx = static_cast<float>(x + padLeft);
  float gy = static_cast<float>(y + padTop);
  float gw = static_cast<float>(width - padLeft - padRight);
  float gh = static_cast<float>(height - padTop - padBottom);

  // Area de grafica
  auto mapY = [&](float val) -> float {
    float norm = (val + 0.15f) / 1.30f;
    return gy + gh * (1.0f - norm);
  };

  // Lineas de referencia 0 y 1 + diagonal lineal
  float y0 = mapY(0.0f);
  float y1 = mapY(1.0f);
  DrawLineEx({gx, y0}, {gx + gw, y0}, 1.0f, Fade(GRAY, 0.50f));
  DrawLineEx({gx, y1}, {gx + gw, y1}, 1.0f, Fade(GRAY, 0.50f));
  DrawLineEx({gx, y0}, {gx, y1}, 1.0f, Fade(GRAY, 0.50f));
  DrawLineEx({gx, y0}, {gx + gw, y1}, 1.0f, Fade(LIGHTGRAY, 0.90f));

  // Curva de easing muestreada
  const int samples = 48;
  for (int i = 0; i < samples; ++i) {
    float t0 = static_cast<float>(i) / static_cast<float>(samples);
    float t1 = static_cast<float>(i + 1) / static_cast<float>(samples);
    Vector2 p0 = {gx + t0 * gw, mapY(ApplyEasing(t0, mode))};
    Vector2 p1 = {gx + t1 * gw, mapY(ApplyEasing(t1, mode))};
    DrawLineEx(p0, p1, 2.0f, Color{65, 75, 95, 255});
  }

  // Puntos activos (u de fmod, e de easing) para cada figura
  DrawCircleV({gx + uLin * gw, mapY(eLin)}, 5.0f, Color{225, 70, 70, 255});
  DrawCircleV({gx + uOsc * gw, mapY(eOsc)}, 5.0f, Color{55, 185, 95, 255});
  DrawCircleV({gx + uOrb * gw, mapY(eOrb)}, 5.0f, Color{55, 135, 230, 255});

  DrawText("u = fmod(t, T) / T", x + 12, y + height - 20, 13,
           Color{90, 98, 112, 255});
}

int main() {
  const int screenWidth = 1280;
  const int screenHeight = 720;

  SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
  InitWindow(screenWidth, screenHeight, "Cinematica 3D en Raylib (C++)");
  SetTargetFPS(60);

  // Configuracion de camara orbital controlada con el mouse
  float camYaw = 0.30f;
  float camPitch = 0.42f;
  float camDistance = 17.5f;
  Vector3 camTarget = {0.0f, 1.6f, 0.0f};

  Camera3D camera = {};
  camera.up = {0.0f, 1.0f, 0.0f};
  camera.fovy = 45.0f;
  camera.projection = CAMERA_PERSPECTIVE;

  // Figuras 3D
  Mesh meshCubo = GenMeshCube(1.25f, 1.25f, 1.25f);
  Model modLineal = LoadModelFromMesh(meshCubo);

  Mesh meshEsfera = GenMeshSphere(0.72f, 14, 18);
  Model modOscilatoria = LoadModelFromMesh(meshEsfera);

  const float coneHeight = 1.30f;
  Mesh meshCono = GenMeshCone(0.58f, coneHeight, 16);
  Model modOrbital = LoadModelFromMesh(meshCono);

  Mesh meshNucleo = GenMeshSphere(0.32f, 12, 16);
  Model modNucleo = LoadModelFromMesh(meshNucleo);

  // Posiciones base y parametros cinematicos
  const Vector3 baseLineal = {-6.0f, 1.5f, 0.0f};
  const Vector3 baseOscilatoria = {0.0f, 2.0f, 0.0f};
  const Vector3 baseOrbital = {6.0f, 1.5f, 0.0f};

  const float recorridoLineal = 2.2f;
  const float amplitudOsc = 1.1f;
  const float radioOrbital = 2.0f;

  const float periodoLineal = 2.4f;
  const float periodoOsc = 2.6f;
  const float periodoOrb = 4.0f;

  // Estado de simulacion
  bool autoAnim = true;
  float animTime = 0.0f;
  float timeScale = 1.0f;
  EasingMode easingMode = EASING_IN_OUT_CUBIC;

  while (!WindowShouldClose()) {
    float dt = GetFrameTime();

    // Controles generales
    if (IsKeyPressed(KEY_SPACE)) {
      autoAnim = !autoAnim;
    }
    if (IsKeyPressed(KEY_E)) {
      easingMode = static_cast<EasingMode>((static_cast<int>(easingMode) + 1) %
                                           static_cast<int>(EASING_COUNT));
    }
    if (IsKeyPressed(KEY_ONE))
      easingMode = EASING_IN_OUT_CUBIC;
    if (IsKeyPressed(KEY_TWO))
      easingMode = EASING_IN_OUT_SINE;
    if (IsKeyPressed(KEY_THREE))
      easingMode = EASING_IN_OUT_BACK;
    if (IsKeyPressed(KEY_FOUR))
      easingMode = EASING_OUT_BOUNCE;
    if (IsKeyPressed(KEY_FIVE))
      easingMode = EASING_LINEAR;

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_KP_ADD) ||
        IsKeyPressed(KEY_EQUAL)) {
      timeScale = Clamp(timeScale + 0.25f, 0.25f, 2.5f);
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_KP_SUBTRACT) ||
        IsKeyPressed(KEY_MINUS)) {
      timeScale = Clamp(timeScale - 0.25f, 0.25f, 2.5f);
    }

    if (IsKeyPressed(KEY_R)) {
      animTime = 0.0f;
      timeScale = 1.0f;
      easingMode = EASING_IN_OUT_CUBIC;
      camYaw = 0.30f;
      camPitch = 0.42f;
      camDistance = 17.5f;
    }

    // Control de camara orbital
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
        IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
      Vector2 delta = GetMouseDelta();
      camYaw -= delta.x * 0.008f;
      camPitch += delta.y * 0.008f;
      camPitch = Clamp(camPitch, 0.08f, 1.45f);
    }
    camDistance -= GetMouseWheelMove() * 1.2f;
    camDistance = Clamp(camDistance, 6.0f, 34.0f);

    camera.target = camTarget;
    camera.position = {
        camTarget.x + camDistance * std::cos(camPitch) * std::sin(camYaw),
        camTarget.y + camDistance * std::sin(camPitch),
        camTarget.z + camDistance * std::cos(camPitch) * std::cos(camYaw)};

    // Actualizacion del tiempo
    if (autoAnim) {
      animTime += dt * timeScale;
    } else {
      float scrubSpeed = 1.5f * dt * timeScale;
      if (IsKeyDown(KEY_RIGHT))
        animTime += scrubSpeed;
      if (IsKeyDown(KEY_LEFT))
        animTime -= scrubSpeed;
    }

    // 1. CINEMATICA LINEAL

    float cicloLin = WrapFmod(animTime, periodoLineal * 2.0f);
    bool linIda = (cicloLin < periodoLineal);
    float uLineal = linIda ? (cicloLin / periodoLineal)
                           : ((cicloLin - periodoLineal) / periodoLineal);
    float eLineal = ApplyEasing(uLineal, easingMode);
    float progLineal = linIda ? eLineal : (1.0f - eLineal);

    Vector3 inicioLineal = {baseLineal.x, baseLineal.y,
                            baseLineal.z - recorridoLineal};
    Vector3 finLineal = {baseLineal.x, baseLineal.y,
                         baseLineal.z + recorridoLineal};
    Vector3 posLineal = Vector3Lerp(inicioLineal, finLineal, progLineal);
    Vector3 despLineal = Vector3Subtract(posLineal, baseLineal);
    Matrix matLineal =
        MatrixTranslate(despLineal.x, despLineal.y, despLineal.z);

    // 2. CINEMATICA OSCILATORIA

    float uOscCiclo = WrapFmod(animTime, periodoOsc) / periodoOsc;
    bool oscSube = (uOscCiclo < 0.5f);
    float uOscMedio =
        oscSube ? (uOscCiclo * 2.0f) : ((uOscCiclo - 0.5f) * 2.0f);
    float eOsc = ApplyEasing(uOscMedio, easingMode);
    float despOscY = oscSube ? Lerp(-amplitudOsc, amplitudOsc, eOsc)
                             : Lerp(amplitudOsc, -amplitudOsc, eOsc);

    Vector3 posOscilatoria = {baseOscilatoria.x, baseOscilatoria.y + despOscY,
                              baseOscilatoria.z};
    Matrix matOscilatoria = MatrixTranslate(0.0f, despOscY, 0.0f);

    // 3. CINEMATICA ORBITAL
    float uOrb = WrapFmod(animTime, periodoOrb) / periodoOrb;
    float eOrb = ApplyEasing(uOrb, easingMode);
    float anguloOrbRad = eOrb * 2.0f * PI;
    float anguloOrbDeg = WrapFmod(anguloOrbRad * RAD2DEG, 360.0f);

    Vector3 offsetOrb = {radioOrbital * std::cos(anguloOrbRad), 0.0f,
                         radioOrbital * std::sin(anguloOrbRad)};
    Vector3 posOrbital = Vector3Add(baseOrbital, offsetOrb);

    // Centrar el cono, acostarlo hacia +Z, alinearlo a la tangente y
    // trasladarlo
    Matrix matCentroCono = MatrixTranslate(0.0f, -coneHeight * 0.5f, 0.0f);
    Matrix matAcostarCono = MatrixRotateX(PI * 0.5f);
    Matrix matTangente = MatrixRotateY(-anguloOrbRad);
    Matrix matTraslacionOrb =
        MatrixTranslate(offsetOrb.x, offsetOrb.y, offsetOrb.z);
    Matrix matOrbital = MatrixMultiply(
        MatrixMultiply(MatrixMultiply(matCentroCono, matAcostarCono),
                       matTangente),
        matTraslacionOrb);

    // Matriz de referencia del cono en angulo 0
    Matrix matOrbRef =
        MatrixMultiply(MatrixMultiply(matCentroCono, matAcostarCono),
                       MatrixTranslate(radioOrbital, 0.0f, 0.0f));

    // DIBUJO 3D

    BeginDrawing();
    ClearBackground(Color{244, 246, 250, 255});

    BeginMode3D(camera);
    DrawGrid(24, 1.0f);

    // 1. Cinematica Lineal (Cubo)
    DrawLocalAxes(baseLineal, 1.5f);
    DrawLine3D(inicioLineal, finLineal, Fade(DARKGRAY, 0.55f));

    // Referencias en extremos A y B
    modLineal.transform = MatrixTranslate(0.0f, 0.0f, -recorridoLineal);
    DrawModelWires(modLineal, baseLineal, 1.0f, Fade(DARKGRAY, 0.28f));
    modLineal.transform = MatrixTranslate(0.0f, 0.0f, recorridoLineal);
    DrawModelWires(modLineal, baseLineal, 1.0f, Fade(DARKGRAY, 0.28f));

    // Vector de desplazamiento desde el origen local
    DrawLine3D(baseLineal, posLineal, Color{215, 115, 0, 255});

    modLineal.transform = matLineal;
    DrawModel(modLineal, baseLineal, 1.0f, Color{225, 70, 70, 255});
    DrawModelWires(modLineal, baseLineal, 1.0f, MAROON);

    // 2. Cinematica Oscilatoria (Esfera)
    DrawLocalAxes(baseOscilatoria, 1.5f);
    Vector3 oscMin = {baseOscilatoria.x, baseOscilatoria.y - amplitudOsc,
                      baseOscilatoria.z};
    Vector3 oscMax = {baseOscilatoria.x, baseOscilatoria.y + amplitudOsc,
                      baseOscilatoria.z};
    DrawLine3D(oscMin, oscMax, Fade(DARKGRAY, 0.55f));
    DrawLine3D({oscMin.x - 0.35f, oscMin.y, oscMin.z},
               {oscMin.x + 0.35f, oscMin.y, oscMin.z}, Fade(DARKGRAY, 0.65f));
    DrawLine3D({oscMax.x - 0.35f, oscMax.y, oscMax.z},
               {oscMax.x + 0.35f, oscMax.y, oscMax.z}, Fade(DARKGRAY, 0.65f));

    // Referencia en punto de equilibrio
    modOscilatoria.transform = MatrixIdentity();
    DrawModelWires(modOscilatoria, baseOscilatoria, 1.0f,
                   Fade(DARKGRAY, 0.32f));

    // Vector de elongacion desde el equilibrio
    DrawLine3D(baseOscilatoria, posOscilatoria, Color{215, 115, 0, 255});

    modOscilatoria.transform = matOscilatoria;
    DrawModel(modOscilatoria, baseOscilatoria, 1.0f, Color{55, 185, 95, 255});
    DrawModelWires(modOscilatoria, baseOscilatoria, 1.0f, DARKGREEN);

    // 3. Cinematica Orbital (Cono orbitando nucleo central)
    DrawLocalAxes(baseOrbital, 1.5f);
    DrawOrbitRing(baseOrbital, radioOrbital, 64, Fade(DARKGRAY, 0.55f));

    // Nucleo central de referencia
    modNucleo.transform = MatrixIdentity();
    DrawModel(modNucleo, baseOrbital, 1.0f, Color{235, 170, 35, 255});
    DrawModelWires(modNucleo, baseOrbital, 1.0f, Color{165, 95, 0, 255});

    // Referencia de inicio de orbita (angulo 0)
    modOrbital.transform = matOrbRef;
    DrawModelWires(modOrbital, baseOrbital, 1.0f, Fade(DARKGRAY, 0.28f));

    // Radio vector desde el centro hasta el cuerpo orbital
    DrawLine3D(baseOrbital, posOrbital, Color{215, 115, 0, 255});

    modOrbital.transform = matOrbital;
    DrawModel(modOrbital, baseOrbital, 1.0f, Color{55, 135, 230, 255});
    DrawModelWires(modOrbital, baseOrbital, 1.0f, DARKBLUE);

    EndMode3D();

    // ETIQUETAS 3D Y PANELES HUD
    S DrawLabel3D("1. LINEAL (Cubo)", {baseLineal.x, 3.8f, baseLineal.z},
                  camera, Color{195, 45, 45, 255});
    DrawLabel3D("2. OSCILATORIA (Esfera)",
                {baseOscilatoria.x, 4.2f, baseOscilatoria.z}, camera,
                Color{25, 135, 65, 255});
    DrawLabel3D("3. ORBITAL (Cono)", {baseOrbital.x, 3.8f, baseOrbital.z},
                camera, Color{30, 100, 195, 255});

    int w = GetScreenWidth();
    int h = GetScreenHeight();

    // Panel superior izquierdo con valores en tiempo real
    DrawRectangle(16, 16, 475, 178, Fade(WHITE, 0.90f));
    DrawRectangleLines(16, 16, 475, 178, Fade(GRAY, 0.45f));
    DrawText("Cinematica 3D en Raylib (C++)", 28, 26, 20,
             Color{30, 35, 45, 255});
    DrawText(autoAnim ? "Modo: AUTOMATICO [ESPACIO para pausa/manual]"
                      : "Modo: MANUAL [Flechas Izq/Der: ajustar tiempo]",
             28, 52, 15,
             autoAnim ? Color{25, 135, 65, 255} : Color{190, 110, 10, 255});

    char buf[160];
    std::snprintf(buf, sizeof(buf), "Easing: %-19s | Vel: %.2fx | t=%.2fs",
                  GetEasingName(easingMode), timeScale, animTime);
    DrawText(buf, 28, 76, 15, Color{55, 62, 75, 255});

    std::snprintf(buf, sizeof(buf),
                  "Lineal      : u=%.2f  e=%.2f  z=%+.2f (%s)", uLineal,
                  eLineal, despLineal.z, linIda ? "ida" : "vuelta");
    DrawText(buf, 28, 104, 16, Color{195, 45, 45, 255});

    std::snprintf(buf, sizeof(buf),
                  "Oscilatoria : u=%.2f  e=%.2f  y=%+.2f (%s)", uOscMedio, eOsc,
                  despOscY, oscSube ? "sube" : "baja");
    DrawText(buf, 28, 130, 16, Color{25, 135, 65, 255});

    std::snprintf(buf, sizeof(buf),
                  "Orbital     : u=%.2f  e=%.2f  ang=%5.1f deg", uOrb, eOrb,
                  anguloOrbDeg);
    DrawText(buf, 28, 156, 16, Color{30, 100, 195, 255});

    // Panel superior derecho con grafica de la curva de easing
    if (w >= 760) {
      DrawEasingGraph(w - 236, 16, 220, 178, easingMode, uLineal, eLineal,
                      uOscMedio, eOsc, uOrb, eOrb);
    }

    // Barra inferior de controles
    DrawRectangle(0, h - 42, w, 42, Fade(WHITE, 0.92f));
    DrawLine(0, h - 42, w, h - 42, Fade(GRAY, 0.35f));
    if (autoAnim) {
      DrawText("Mouse: Orbitar/Zoom  |  1-5 o E: Easing  |  Arriba/Abajo: "
               "Velocidad  |  ESPACIO: Pausa  |  R: Reiniciar",
               18, h - 29, 15, Color{55, 62, 75, 255});
    } else {
      DrawText("Izq/Der: Mover tiempo t  |  1-5 o E: Easing  |  Arriba/Abajo: "
               "Velocidad  |  ESPACIO: Reanudar  |  R: Reiniciar",
               18, h - 29, 15, Color{55, 62, 75, 255});
    }

    EndDrawing();
  }

  // Liberar memoria de modelos
  UnloadModel(modLineal);
  UnloadModel(modOscilatoria);
  UnloadModel(modOrbital);
  UnloadModel(modNucleo);

  CloseWindow();
  return 0;
}
