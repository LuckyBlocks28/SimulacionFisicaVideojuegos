#pragma once
#include "ObjetoPinball.h"
#include "Practica5/VientoSR.h"
#include "ParticleSystem.h"
#include "ForceSystem.h"
#include "TyphoonForceEmissor.h"
#include "CilinderGeometry.h"
#include <random>
#include <cmath>
#include <functional>

class TunelVientoPinball : public ObjetoPinball {
public:
	enum class EstadoTunel { INACTIVO, ENTRANDO_Z, VIAJANDO, SALIENDO_Z };

	TunelVientoPinball(
		PxPhysics* physics,
		PxScene* scene,
		const PxVec3& puntoEntrada,
		const PxVec3& puntoSalida,
		float profundidadZ = -4.5f,
		const Vector3& velSalida = Vector3(0.0f, 0.0f, 0.0f),
		const Vector4& colorEntrada = Vector4(0.1f, 0.85f, 1.0f, 0.55f),
		const Vector4& colorSalida = Vector4(0.2f, 1.0f, 0.35f, 0.55f)
	);
	~TunelVientoPinball() override;

	void update(float t) override;
	void onCollision(ObjetoPinball* otro) override;

	void setPelota(ObjetoPinball* p) { _pelota = p; }

	void setOnEnter(std::function<void()> cb) { _onEnter = cb; }

private:
	PxVec3 _entrada;
	PxVec3 _salida;
	Vector3 _mitades;
	float _profundidadZ;
	Vector3 _velSalida;

	VientoSR _vientoEntrarZ;
	VientoSR _vientoViaje;
	VientoSR _vientoSalirZ;


	// --- Sistemas de partículas y torbellinos (Entrada y Salida) ---
	ParticleSystem* _psEntrada = nullptr;
	ForceSystem* _fsEntrada = nullptr;
	TyphoonForceEmissor* _torbellinoEntrada = nullptr;

	ParticleSystem* _psSalida = nullptr;
	ForceSystem* _fsSalida = nullptr;
	TyphoonForceEmissor* _torbellinoSalida = nullptr;

	Vector4 _colorEntrada;
	Vector4 _colorSalida;
	
	void inicializarTorbellinos();

	EstadoTunel _estado = EstadoTunel::INACTIVO;
	ObjetoPinball* _pelota = nullptr;
	float _cooldown = 0.0f;

	std::function<void()> _onEnter = nullptr;
};