#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
#include "PxPhysicsAPI.h"
#include "RenderUtils.hpp"

using namespace physx;

class FondoSynthwave
{
public:
	FondoSynthwave(
		int numBarras = 24,
		float yMin = -40.0f,
		float yMax = 90.0f,
		float ancho = 120.0f,
		float xCentro = 0.0f,
		float zPos = -15.0f,
		const Vector4& color1 = Vector4(0.10f, 0.02f, 0.20f, 1.0f), // Por defecto: morado oscuro
		const Vector4& color2 = Vector4(0.45f, 0.05f, 0.35f, 1.0f), // Por defecto: magenta oscuro
		const Vector4& color3 = Vector4(0.95f, 0.25f, 0.15f, 1.0f)  // Por defecto: rojo/naranja atardecer
	);

	void setColores(const Vector4& c1, const Vector4& c2, const Vector4& c3);
	~FondoSynthwave();

	void update(float t);

private:
	void crearFranjas(int numFranjas, float minY, float maxY, float semiAncho, float centroX, float posZ);
	void limpiar();

	std::vector<RenderItem*> _franjas;
	std::vector<PxTransform*> _transforms;
	float _tiempo = 0.0f;

	Vector4 _color1;
	Vector4 _color2;
	Vector4 _color3;
};