#pragma once
#include "ObjetoPinball.h"
#include "ParticleSystem.h"
#include "ForceSystem.h"
#include "ExplosionForceEmissor.h"
#include <cmath>
#include <random>
#include <functional>

class BumperPinball : public ObjetoPinball {
public:
	enum class FormaBumper { CIRCULAR, RECTANGULAR };

	// Constructor para bumper CIRCULAR (esfera / cilindro vertical visto de frente)
	BumperPinball(
		PxPhysics* physics,
		PxScene* scene,
		const PxVec3& posicion,
		float radio,
		float fuerzaRebote = 22.0f,
		const Vector4& color = Vector4(0.95f, 0.2f, 0.8f, 1.0f)
	);

	// Constructor para bumper RECTANGULAR con rotación por cuaternión manual (en grados sobre eje Z)
	BumperPinball(
		PxPhysics* physics,
		PxScene* scene,
		const PxVec3& posicion,
		const Vector3& halfExtents,
		const PxQuat& rotacionManual,
		float fuerzaRebote = 22.0f,
		const Vector4& color = Vector4(1.0f, 0.65f, 0.1f, 1.0f)
	);

	~BumperPinball() override;

	void update(float t) override;
	void onCollision(ObjetoPinball* otro) override;

	// Utilidad estática para construir un cuaternión a mano en el eje Z
	static PxQuat crearQuatRotacionZ(float anguloGrados);

	void setOnHit(std::function<void()> cb) { _onHit = cb; }

private:
	FormaBumper _forma;
	float _fuerzaRebote;
	PxMaterial* _materialElastico;

	// Impulso diferido para no escribir en PhysX dentro de onCollision()
	PxRigidDynamic* _pelotaARebotar = nullptr;
	PxVec3 _velocidadPendiente = PxVec3(0.0f);

	//Cambio de color
	RenderItem* _ri = nullptr;
	float _hue = 320.0f;           // Empieza en rosa (320° en el círculo cromático)
	float _velocidadHue = 240.0f;  // Grados por segundo a los que cambia de color
	float _tiempoColor = 0.0f;     // Tiempo restante cambiando de color tras el golpe
	float _duracionColor = 1.5f;   // Segundos que sigue cambiando tras cada colisión

	static Vector4 hsvToRgb(float h, float s, float v);

	ParticleSystem* _particleSystem = nullptr;
	ForceSystem* _forceSystem = nullptr;
	ExplosionForceEmissor* _explosion = nullptr;
	bool _detonarExplosion = false;

	void inicializarExplosion(const PxVec3& posicion);
	void lanzarRafagaExplosion();

	std::function<void()> _onHit = nullptr;
};