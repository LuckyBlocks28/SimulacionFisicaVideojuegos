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
	// MUELLE Y PELOTA (Carril derecho en X = 16.0)
	// =========================================================
	_gestor->agregar(new MuellePinball(
		_physics, _scene,
		PxTransform(Vector3(16.0f, 4.0f, 0.0f)),
		7.5f,   // Compresión máxima mayor para aprovechar la altura extra
		220.0f, // Mayor constante elástica k para llegar al techo en Y = 46
		7.0f    // Amortiguación
	));

	// Única pelota inicial apoyada sobre el cabezal del muelle
	PelotaPinball* pelota = new PelotaPinball(
		_physics, _scene,
		PxTransform(Vector3(16.0f, 5.45f, 0.0f))
	);
	_gestor->agregar(pelota);

	// =========================================================
	// CARRIL DE LANZAMIENTO Y DEFLECTOR SUPERIOR
	// =========================================================
	// Pared exterior derecha (X = 17.5, altura hasta Y = 46.5)
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(17.5f, 21.0f, 0.0f)),
		Vector3(0.4f, 25.5f, 1.5f),
		Vector4(0.4f, 0.4f, 0.4f, 1.0f),
		"pared_derecha"
	));

	// Pared interior del carril (X = 14.5; deja salida abierta arriba a partir de Y = 36.5)
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(14.5f, 16.5f, 0.0f)),
		Vector3(0.4f, 20.0f, 1.5f),
		Vector4(0.4f, 0.4f, 0.4f, 1.0f),
		"pared_carril_izq"
	));

	// Techo del tablero (Y = 46.5, cubre desde X = -18.5 hasta X = 17.5)
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(-0.5f, 46.5f, 0.0f)),
		Vector3(18.5f, 0.4f, 1.5f),
		Vector4(0.4f, 0.4f, 0.4f, 1.0f),
		"techo"
	));

	// Deflector superior derecho (desvía la bola hacia la izquierda al salir del carril)
	PxQuat rotDeflector(PxPi / 4.0f, PxVec3(0.0f, 0.0f, -1.0f));
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(15.6f, 43.8f, 0.0f), rotDeflector),
		Vector3(3.4f, 0.35f, 1.5f),
		Vector4(0.9f, 0.3f, 0.2f, 1.0f),
		"deflector_salida"
	));

	// =========================================================
	// PARED IZQUIERDA Y EMBUDOS HACIA LAS PALAS
	// =========================================================
	// Pared exterior izquierda (X = -18.5, hasta Y = 46.5)
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(-18.5f, 25.0f, 0.0f)),
		Vector3(0.4f, 21.5f, 1.5f),
		Vector4(0.4f, 0.4f, 0.4f, 1.0f),
		"pared_izquierda"
	));

	// Rampa embudo izquierda: guía la bola desde X = -18.5 hasta la pala izq (X = -7.2)
	PxQuat rotEmbudoIzq(-PxPi / 6.0f, PxVec3(0.0f, 0.0f, 1.0f)); // -30°
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(-10.8f, 5.9f, 0.0f), rotEmbudoIzq),
		Vector3(3.6f, 0.35f, 1.5f),
		Vector4(0.3f, 0.6f, 0.9f, 1.0f),
		"embudo_izq"
	));

	// Rampa embudo derecha: guía la bola desde la pared del carril (X = 14.5) hasta la pala der (X = 3.2)
	PxQuat rotEmbudoDer(PxPi / 6.0f, PxVec3(0.0f, 0.0f, 1.0f)); // +30°
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(6.8f, 5.9f, 0.0f), rotEmbudoDer),
		Vector3(3.6f, 0.35f, 1.5f),
		Vector4(0.3f, 0.6f, 0.9f, 1.0f),
		"embudo_der"
	));

	// =========================================================
	// LAS DOS PALAS (FLIPPERS) CENTRADAS EN X = -2.0
	// =========================================================
	// Pala izquierda: pivote en X = -7.8, Y = 4.0 -> alcanza hasta X = -2.6 (Flecha Izquierda)
	_gestor->agregar(new FlippersPinball(
		_physics, _scene,
		PxTransform(Vector3(-7.8f, 4.0f, 0.0f)),
		true,
		1,
		5.2f
	));

	// Pala derecha: pivote en X = 3.8, Y = 4.0 -> alcanza hasta X = -1.4 (Flecha Derecha)
	_gestor->agregar(new FlippersPinball(
		_physics, _scene,
		PxTransform(Vector3(3.8f, 4.0f, 0.0f)),
		false,
		2,
		5.2f
	));

	// =========================================================
	// BUMPERS (con espacio extra para añadir más)
	// =========================================================
	// Trío de bumpers circulares en la zona alta
	_gestor->agregar(new BumperPinball(
		_physics, _scene,
		PxVec3(-9.5f, 33.0f, 0.0f),
		1.0f,
		28.0f,
		Vector4(0.95f, 0.2f, 0.8f, 1.0f)
	));

	_gestor->agregar(new BumperPinball(
		_physics, _scene,
		PxVec3(5.5f, 33.0f, 0.0f),
		1.0f,
		28.0f,
		Vector4(0.95f, 0.2f, 0.8f, 1.0f)
	));

	_gestor->agregar(new BumperPinball(
		_physics, _scene,
		PxVec3(-2.0f, 27.0f, 0.0f),
		1.0f,
		28.0f,
		Vector4(0.2f, 0.9f, 0.5f, 1.0f)
	));

	// Bumper rectangular inclinado en la zona media (cuaternión manual 30° en Z)
	PxQuat rotBumperIzq = BumperPinball::crearQuatRotacionZ(20.0f);
	_gestor->agregar(new BumperPinball(
		_physics, _scene,
		PxVec3(-7.0f, 18.0f, 0.0f),
		Vector3(2.0f, 0.45f, 1.0f), // Semiancho reducido de 3.2 a 2.0
		rotBumperIzq,
		25.0f,
		Vector4(1.0f, 0.65f, 0.1f, 1.0f)
	));

	// Bumper rectangular DERECHO (más corto e inclinado -20°)
	PxQuat rotBumperDec = BumperPinball::crearQuatRotacionZ(-20.0f);
	_gestor->agregar(new BumperPinball(
		_physics, _scene,
		PxVec3(3.0f, 18.0f, 0.0f),
		Vector3(2.0f, 0.45f, 1.0f), // Semiancho reducido de 3.2 a 2.0
		rotBumperDec,
		25.0f,
		Vector4(1.0f, 0.65f, 0.1f, 1.0f)
	));

	// =========================================================
	// TUNEL DE VIENTO
	// =========================================================
	TunelVientoPinball* tunel = new TunelVientoPinball(
		_physics, _scene,
		PxVec3(-15.5f, 10.0f, 0.0f),       // Entrada (cian) - zona media-baja izquierda
		PxVec3(-2.0f, 41.0f, 0.0f),        // Salida (verde) - parte alta central del tablero
		-4.5f,                             // Profundidad en Z por detrás del tablero
		Vector3(6.0f, 2.0f, 0.0f),         // Empujón al salir (hacia la derecha)
		Vector4(0.1f, 0.85f, 1.0f, 0.55f), // Color entrada (cian)
		Vector4(0.2f, 1.0f, 0.35f, 0.55f)  // Color salida (verde)
	);
	tunel->setPelota(pelota);
	_gestor->agregar(tunel);

	// =========================================================
	// SUELO INFERIOR DE RESCATE (O ZONA DE MUERTE)
	// =========================================================
	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(-2.0f, -2.5f, 0.0f)),
		Vector3(16.5f, 0.4f, 1.5f),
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
	SetCameraLocked(false);
	delete _gestor;
	_gestor = nullptr;
}

void PinballScene::keyPress(unsigned char key)
{
	switch (toupper(key)) {
	case 'z':
	case 'Z': // Activa o desactiva la escena Pinball
		_activa = !_activa;
		if (_activa) {
			construirTablero();
			SetCameraLocked(true, PxVec3(-0.5f, 22.0f, 68.0f), PxVec3(0.0f, 0.0f, -1.0f));
		}
		else {
			_gestor->limpiar();
			SetCameraLocked(false);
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