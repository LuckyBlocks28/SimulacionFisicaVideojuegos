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

	_puntuacion = 0;
	_gameOver = false;

	_gestor->agregar(new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(-0.5f, 22.0f, -1.8f)),
		Vector3(19.0f, 26.5f, 0.25f),
		Vector4(0.06f, 0.05f, 0.12f, 1.0f),
		"pared_trasera"
	));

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
	BumperPinball* b1 = new BumperPinball(
		_physics, _scene,
		PxVec3(-9.5f, 33.0f, 0.0f),
		1.0f, 28.0f, Vector4(0.95f, 0.2f, 0.8f, 1.0f)
	);
	b1->setOnHit([this]() { sumarPuntos(100); });
	_gestor->agregar(b1);

	BumperPinball* b2 = new BumperPinball(
		_physics, _scene,
		PxVec3(5.5f, 33.0f, 0.0f),
		1.0f, 28.0f, Vector4(0.95f, 0.2f, 0.8f, 1.0f)
	);
	b2->setOnHit([this]() { sumarPuntos(100); });
	_gestor->agregar(b2);

	BumperPinball* b3 = new BumperPinball(
		_physics, _scene,
		PxVec3(-2.0f, 27.0f, 0.0f),
		1.0f, 28.0f, Vector4(0.2f, 0.9f, 0.5f, 1.0f)
	);
	b3->setOnHit([this]() { sumarPuntos(100); });
	_gestor->agregar(b3);

	PxQuat rotBumperIzq = BumperPinball::crearQuatRotacionZ(20.0f);
	BumperPinball* bRectIzq = new BumperPinball(
		_physics, _scene,
		PxVec3(-7.0f, 18.0f, 0.0f),
		Vector3(2.0f, 0.45f, 1.0f),
		rotBumperIzq, 25.0f, Vector4(1.0f, 0.65f, 0.1f, 1.0f)
	);
	bRectIzq->setOnHit([this]() { sumarPuntos(150); });
	_gestor->agregar(bRectIzq);

	PxQuat rotBumperDec = BumperPinball::crearQuatRotacionZ(-20.0f);
	BumperPinball* bRectDer = new BumperPinball(
		_physics, _scene,
		PxVec3(3.0f, 18.0f, 0.0f),
		Vector3(2.0f, 0.45f, 1.0f),
		rotBumperDec, 25.0f, Vector4(1.0f, 0.65f, 0.1f, 1.0f)
	);
	bRectDer->setOnHit([this]() { sumarPuntos(150); });
	_gestor->agregar(bRectDer);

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
	tunel->setOnEnter([this]() { sumarPuntos(250); });
	_gestor->agregar(tunel);

	// =========================================================
	// SUELO INFERIOR DE RESCATE (O ZONA DE MUERTE)
	// =========================================================
	ObstaculoCajaPinball* sueloInferior = new ObstaculoCajaPinball(
		_physics, _scene,
		PxTransform(Vector3(-2.0f, -2.5f, 0.0f)),
		Vector3(16.5f, 0.4f, 1.5f),
		Vector4(0.25f, 0.25f, 0.25f, 1.0f),
		"suelo_inferior"
	);
	sueloInferior->setOnPelotaPerdida([this]() {
		quitarUnaVida();
		if (_vidas <= 0) {
			_gameOver = true; // Avisamos a main.cpp de que se acabaron las vidas
		}
		});

	_gestor->agregar(sueloInferior);

	delete m_ForceSystem;
	m_ForceSystem = nullptr;
	delete m_particleSystem;
	m_particleSystem = nullptr;

	// Gravedad en 0 para que dentro del tablero el chorro vaya totalmente recto en -X
	Vector3D<float> gravity(0.0f, 0.0f, 0.0f);
	Vector3D<float> minBounds(-45.0f, -25.0f, -15.0f);
	Vector3D<float> maxBounds(30.0f, 15.0f, 15.0f);
	float pSize = 0.45f;
	float lifeT = 4.0f;
	float freq = 45.0f;
	Vector4 pColor = Vector4(0.8f, 0.95f, 1.0f, 1.0f);

	m_particleSystem = new ParticleSystem(gravity, minBounds, maxBounds, Particle::TYPE::MOVING);
	m_ForceSystem = new ForceSystem(m_particleSystem);

	// 1) EMISOR: nace en la derecha (X = 14.0), bajo las palas (Y = 0.5) y sale recto en -X
	Vector3D<float> pos(14.0f, 0.5f, 0.0f);
	Vector3D<float> dir(-1.0f, 0.0f, 0.0f);

	Emissor* emissor = new Emissor(
		m_particleSystem,
		pos,
		dir,
		new CilinderGeometry(pos, dir, 1.3f, 2.0f, 1.3f),
		pSize,
		lifeT,
		pColor,
		12.0f, 18.0f,
		0.5f,
		0.15f,
		freq,
		true,
		Emissor::DENSITYFUNTION::NORMAL
	);
	emissor->setColorGradient(
		Vector4(0.8f, 0.95f, 1.0f, 1.0f), // Blanco azulado (nace)
		Vector4(0.1f, 0.4f, 1.0f, 1.0f)   // Azul eléctrico (muere)
	);
	m_particleSystem->addEmissor(emissor);

	// AIRE: situado FUERA de la pared izquierda (X < -18.5)
	// Solo afecta a las partículas cuando ya han salido del pinball y las curva suavemente hacia abajo
	Vector3D<float> windPos(-24.5f, 5.0f, 0.0f);
	Vector3D<float> windDir(0.0f, -1.0f, 0.0f);
	CilinderGeometry* windVolume = new CilinderGeometry(
		windPos,
		windDir,
		6.0f,  // Radio: cubre desde X = -18.5 aprox. hacia la izquierda (-30.5)
		20.0f, // Altura vertical de la zona de viento
		6.0f
	);
	AirForceEmissor* airEmissor = new AirForceEmissor(
		windPos,
		windDir,
		windVolume,
		Vector3D<float>(0.0f, -12.0f, 0.0f), // Empuje LEVE hacia abajo (-Y)
		1.5f,
		0.3f,
		true
	);
	m_ForceSystem->addForceEmmiter(airEmissor);


	// =========================================================
	// CANTIDAD DE VIDAS
	// =========================================================
	crearIndicadorVidas();
	
	delete _fondo;
	_fondo = new FondoSynthwave();
}

void PinballScene::update(float t)
{
	if (!_activa || !_gestor) return;
	_gestor->update(t);
	if (_fondo) _fondo->update(t);

	if (m_ForceSystem) m_ForceSystem->update(t);
	if (m_particleSystem) m_particleSystem->update(t);

	// Animación continua de color para las esferas de vidas
	_tiempoColorVidas += t * 3.0f;
	for (size_t i = 0; i < _esferasVidas.size(); ++i) {
		if (_esferasVidas[i]) {
			float fase = _tiempoColorVidas + static_cast<float>(i) * 1.2f;
			float r = 0.5f + 0.5f * std::sin(fase);
			float g = 0.5f + 0.5f * std::sin(fase + 2.094f);
			float b = 0.5f + 0.5f * std::sin(fase + 4.188f);
			_esferasVidas[i]->color = Vector4(r, g, b, 1.0f);
		}
	}
}

void PinballScene::cleanup()
{
	limpiarIndicadorVidas();
	SetCameraLocked(false);
	delete _gestor;
	_gestor = nullptr;
	delete _fondo;
	_fondo = nullptr;
	delete m_ForceSystem;
	m_ForceSystem = nullptr;
	delete m_particleSystem;
	m_particleSystem = nullptr;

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
			limpiarIndicadorVidas();
			delete m_ForceSystem;
			m_ForceSystem = nullptr;
			delete m_particleSystem;
			m_particleSystem = nullptr;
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
void PinballScene::crearIndicadorVidas()
{
	limpiarIndicadorVidas();
	_vidas = 3;
	_tiempoColorVidas = 0.0f;

	float radio = 1.5f;       // Más grandes
	float posX = -23.5f;      // Un poco más separadas de la pared (X = -18.5)
	float startY = 43.0f;
	float separacionY = 3.8f; // Mayor separación para que no se toquen

	for (int i = 0; i < _vidas; ++i) {
		PxTransform* tr = new PxTransform(PxVec3(posX, startY - i * separacionY, 0.0f));
		PxShape* shape = CreateShape(PxSphereGeometry(radio));
		RenderItem* item = new RenderItem(shape, tr, Vector4(1.0f, 1.0f, 1.0f, 1.0f));

		_transformsVidas.push_back(tr);
		_esferasVidas.push_back(item);
	}
}

void PinballScene::quitarUnaVida()
{
	if (_vidas <= 0) return;

	_vidas--;
	if (!_esferasVidas.empty()) {
		RenderItem* item = _esferasVidas.back();
		if (item) item->release();
		_esferasVidas.pop_back();
	}
	if (!_transformsVidas.empty()) {
		delete _transformsVidas.back();
		_transformsVidas.pop_back();
	}
}

void PinballScene::limpiarIndicadorVidas()
{
	for (RenderItem* item : _esferasVidas) {
		if (item) item->release();
	}
	_esferasVidas.clear();

	for (PxTransform* tr : _transformsVidas) {
		delete tr;
	}
	_transformsVidas.clear();
}
void PinballScene::desactivar()
{
	if (!_activa) return;
	_activa = false;
	_gestor->limpiar();
	limpiarIndicadorVidas();
	delete _fondo;
	_fondo = nullptr;
	delete m_ForceSystem;
	m_ForceSystem = nullptr;
	delete m_particleSystem;
	m_particleSystem = nullptr;
	SetCameraLocked(false);
}