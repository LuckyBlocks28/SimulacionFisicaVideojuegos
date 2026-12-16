#include "PinballScene.h"
#include <ctype.h>
#include <iostream>
PinballScene::PinballScene()
{
	_activa = false;
	_physics = nullptr;
	_scene = nullptr;
	_gestor = nullptr;
}

PinballScene::~PinballScene()
{
	cleanup();
}

void PinballScene::init(PxPhysics* physics, PxScene* scene)
{
	_physics = physics;
	_scene = scene;
	_gestor = new GestorPinball(physics, scene);
}

void PinballScene::construirTablero()
{
	_gestor->limpiar();
	// =========================================================
	// MUELLE Y PELOTA (Carril derecho en X = 10)
	// =========================================================
	_gestor->agregar(new MuellePinball(
		_physics, _scene,
		PxTransform(Vector3(10.0f, 4.0f, 0.0f)),
		6.0f,   // Compresión máxima
		140.0f, // Fuerza del muelle
		6.0f    // Amortiguación
	));

	// Única pelota inicial apoyada sobre el cabezal del muelle
	_gestor->agregar(new PelotaPinball(
		_physics, _scene,
		PxTransform(Vector3(10.0f, 5.45f, 0.0f))
	));
	

	// =========================================================
	// 2. CARRIL DE LANZAMIENTO Y DEFLECTOR SUPERIOR
	// =========================================================
	// Pared exterior derecha (cierra tanto el carril como el tablero por la derecha: X = 11.3)
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(11.3f, 14.0f, 0.0f)),
		Vector3(0.3f, 16.0f, 1.5f),
		Vector4(0.4f, 0.4f, 0.4f, 1.0f),
		"pared_derecha"
	));

	// Pared interior del carril (separa el carril del tablero; deja hueco arriba a partir de Y = 22)
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(8.7f, 10.0f, 0.0f)),
		Vector3(0.3f, 12.0f, 1.5f),
		Vector4(0.4f, 0.4f, 0.4f, 1.0f),
		"pared_carril_izq"
	));

	// Techo del tablero (evita que la pelota salga volando por arriba: Y = 29.5)
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(-0.5f, 29.5f, 0.0f)),
		Vector3(12.0f, 0.4f, 1.5f),
		Vector4(0.4f, 0.4f, 0.4f, 1.0f),
		"techo"
	));

	// Deflector superior derecho (desvía la bola hacia la izquierda al subir por el carril)
	PxQuat rotDeflector(PxPi / 4.0f, PxVec3(0.0f, 0.0f, -1.0f));
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(9.8f, 27.5f, 0.0f), rotDeflector),
		Vector3(2.4f, 0.3f, 1.5f),
		Vector4(0.9f, 0.3f, 0.2f, 1.0f),
		"deflector_salida"
	));
	// =========================================================
	// PARED IZQUIERDA Y EMBUDOS HACIA LAS PALAS
	// =========================================================
	// Pared exterior izquierda (X = -11.5)
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(-11.5f, 16.0f, 0.0f)),
		Vector3(0.3f, 14.0f, 1.5f),
		Vector4(0.4f, 0.4f, 0.4f, 1.0f),
		"pared_izquierda"
	));

	// Rampa embudo izquierda: guía la bola desde la pared izquierda (X=-11.5) hasta la pala izq (X=-6.2, Y=4.2)
	PxQuat rotEmbudoIzq(-PxPi / 6.0f, PxVec3(0.0f, 0.0f, 1.0f)); // Inclinada -30° hacia abajo-derecha
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(-8.8f, 5.8f, 0.0f), rotEmbudoIzq),
		Vector3(3.1f, 0.3f, 1.5f),
		Vector4(0.3f, 0.6f, 0.9f, 1.0f),
		"embudo_izq"
	));

	// Rampa embudo derecha: guía la bola desde la pared del carril (X=8.7) hasta la pala der (X=3.2, Y=4.2)
	PxQuat rotEmbudoDer(PxPi / 6.0f, PxVec3(0.0f, 0.0f, 1.0f)); // Inclinada +30° hacia abajo-izquierda
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(6.0f, 5.8f, 0.0f), rotEmbudoDer),
		Vector3(3.2f, 0.3f, 1.5f),
		Vector4(0.3f, 0.6f, 0.9f, 1.0f),
		"embudo_der"
	));

	// =========================================================
	// LAS DOS PALAS (FLIPPERS) CENTRADAS EN EL EMBUDO
	// =========================================================
	// Pala izquierda: pivote en X = -6.0, Y = 4.0 -> alcanza hasta X = -2.2 (Flecha Izquierda)
	_gestor->agregar(new FlippersPinball(
		_physics, _scene,
		PxTransform(Vector3(-6.0f, 4.0f, 0.0f)),
		true,
		1,
		3.8f
	));

	// Pala derecha: pivote en X = 3.0, Y = 4.0 -> alcanza hasta X = -0.8 (Flecha Derecha)
	_gestor->agregar(new FlippersPinball(
		_physics, _scene,
		PxTransform(Vector3(3.0f, 4.0f, 0.0f)),
		false,
		2,
		3.8f
	));

	// =========================================================
	// SUELO INFERIOR DE RESCATE (O ZONA DE MUERTE)
	// =========================================================
	// Si se cuela entre las palas, cae a esta bandeja inferior en Y = -2 (pulsa R para reiniciar)
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(-1.5f, -2.0f, 0.0f)),
		Vector3(10.0f, 0.4f, 1.5f),
		Vector4(0.25f, 0.25f, 0.25f, 1.0f),
		"suelo_inferior"
	));
}

void PinballScene::update(float t)
{
	if (!_activa || !_gestor) return;
	_gestor->update(t);
}

void PinballScene::cleanup()
{
	delete _gestor;
	_gestor = nullptr;
}

void PinballScene::keyPress(unsigned char key)
{
	switch (toupper(key)) {
	case 'Z': // Activa o desactiva la escena Pinball
		_activa = !_activa;
		if (_activa) {
			construirTablero();
		}
		else {
			_gestor->limpiar();
		}
		break;

	case 'R': // Tecla rápida para reiniciar todo el tablero
		if (_activa) {
			construirTablero();
		}
		break;

	default:
		if (_activa && _gestor) {
			_gestor->keyPress(key); // Reenvía la tecla Espacio al muelle
		}
		break;
	}
}

void PinballScene::keyRelease(unsigned char key)
{
	if (!_activa || !_gestor) return;
	_gestor->keyRelease(key); // Reenvía al muelle cuando sueltas Espacio
}

void PinballScene::onCollision(PxActor* actor1, PxActor* actor2)
{
	if (!_activa || !_gestor) return;
	_gestor->onCollision(actor1, actor2);
}