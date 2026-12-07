#include "TyphoonForceEmissor.h"

TyphoonForceEmissor::TyphoonForceEmissor(Vector3D<float> pos, Vector3D<float> dir, Geometry* g, float K, float k1, float k2, bool active) :
	AirForceEmissor(pos, dir, g, Vector3D<float>(0.0f, 0.0f, 0.0f), k1, k2, active), m_K(K)
{
}

Vector3D<float> TyphoonForceEmissor::getWindVelocityAt(const Vector3D<float>& particlePos) const
{
	float dx = particlePos.getX() - m_position.getX();
	float dy = particlePos.getY() - m_position.getY();
	float dz = particlePos.getZ() - m_position.getZ();

	// 1. Radio objetivo: crece ligeramente con la altura para forma de embudo (de 3 a 12 unidades)
	float targetRadius = 3.0f + (dy * 0.18f);
	float currentRadius = std::sqrt(dx * dx + dz * dz);

	// 2. Fuerza radial: si está fuera del radio objetivo, succiona hacia adentro;
	// si está muy pegada al eje (ojo del huracán), empuja ligeramente hacia afuera.
	float radialPull = 0.0f;
	if (currentRadius > 0.001f) {
		radialPull = (targetRadius - currentRadius) * 1.5f;
	}

	// Normalizamos dirección radial en XZ
	float dirX = (currentRadius > 0.001f) ? (dx / currentRadius) : 0.0f;
	float dirZ = (currentRadius > 0.001f) ? (dz / currentRadius) : 0.0f;

	// 3. Velocidad tangencial (giro en sentido antihorario)
	// Multiplicamos por un factor constante para que gire rápido incluso cerca del eje
	float swirlSpeed = 25.0f;
	float tangX = -dirZ * swirlSpeed;
	float tangZ = dirX * swirlSpeed;

	// 4. Ascenso moderado para que dé varias vueltas antes de llegar arriba
	float upSpeed = max(0.0f, (50.0f - dy) * 0.35f);

	Vector3D<float> whirlwindVel(
		tangX + (dirX * radialPull),
		upSpeed,
		tangZ + (dirZ * radialPull)
	);

	return whirlwindVel * m_K;
}
