#pragma once
#include <PxPhysicsAPI.h>
#include "GestorPinball.h"
#include "FondoSynthwave.h"

#include "ForceSystem.h"
#include "AirForceEmissor.h"

#include "ParticleSystem.h"
#include "Emissor.h"

#include "CilinderGeometry.h"

using namespace physx;

class PinballScene
{
public:
	PinballScene();
	~PinballScene();

	void init(PxPhysics* physics, PxScene* scene);
	void update(float t);
	void cleanup();
	void keyPress(unsigned char key);
	void keyRelease(unsigned char key);

	// Recibe las colisiones desde main.cpp
	void onCollision(PxActor* actor1, PxActor* actor2);

	inline int getPuntuacion() const noexcept { return _puntuacion; }
	inline void sumarPuntos(int cantidad) noexcept { _puntuacion += cantidad; }

	bool isActive() const noexcept{ return _activa; }
	bool isGameOver() const noexcept { return _gameOver; }
	void resetGameOver() noexcept  { _gameOver = false; }
	void desactivar(); // Para limpiar el tablero al pasar a la pantalla de puntuación

protected:

	int _puntuacion = 0;

	void construirTablero();

	bool _activa;
	PxPhysics* _physics;
	PxScene* _scene;

	GestorPinball* _gestor;

	//==================================
	// VIDAS DEL JUGADOR
	//==================================
	int _vidas = 3;
	std::vector<RenderItem*> _esferasVidas;
	std::vector<physx::PxTransform*> _transformsVidas;
	float _tiempoColorVidas = 0.0f;

	void crearIndicadorVidas();
	void quitarUnaVida();
	void limpiarIndicadorVidas();

	FondoSynthwave* _fondo = nullptr;

	ParticleSystem* m_particleSystem = nullptr;
	ForceSystem* m_ForceSystem = nullptr;

	bool _gameOver = false;
};

