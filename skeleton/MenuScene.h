#pragma once
#include <vector>
#include <string>
#include <PxPhysicsAPI.h>
#include "RenderUtils.hpp"
#include "FondoSynthwave.h"
#include "Proyectile.h" // <-- Incluye tu clase Proyectile

using namespace physx;

class MenuScene
{
public:
	MenuScene();
	~MenuScene();

	void init(PxPhysics* physics, PxScene* scene);
	void activar();
	void desactivar();
	void update(float t);
	void cleanup();

	void mouseClick(int button, int state, int x, int y);

	bool isActive() const { return _activa; }
	bool debeIniciarPinball() const { return _iniciarPinball; }
	void resetTrigger() { _iniciarPinball = false; }

private:
	void dispararProyectil();

	bool _activa = false;
	bool _iniciarPinball = false;

	PxPhysics* _physics = nullptr;
	PxScene* _scene = nullptr;

	FondoSynthwave* _fondo = nullptr;

	// Cubo PLAY (ahora solo es un objeto visual de referencia en Z = 0)
	PxRigidStatic* _actorPlay = nullptr;
	RenderItem* _renderPlay = nullptr;
	float _playZ = 0.0f;

	// Tus proyectiles de la práctica anterior
	std::vector<Proyectile*> _proyectiles;
};