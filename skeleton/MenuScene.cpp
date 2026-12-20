#include "MenuScene.h"

MenuScene::MenuScene() {}

MenuScene::~MenuScene()
{
	cleanup();
}

void MenuScene::init(PxPhysics* physics, PxScene* scene)
{
	_physics = physics;
	_scene = scene;
}

void MenuScene::activar()
{
	if (_activa || !_physics || !_scene) return;
	_activa = true;
	_iniciarPinball = false;

	// Cámara mirando recto al centro del cubo PLAY (X=0, Y=15, Z=0)
	SetCameraLocked(true, PxVec3(0.0f, 15.0f, 45.0f), PxVec3(0.0f, 0.0f, -1.0f));

	delete _fondo;
	_fondo = new FondoSynthwave(
		24, -40.0f, 90.0f, 120.0f, 0.0f, -15.0f,
		Vector4(0.02f, 0.04f, 0.16f, 1.0f), // Azul noche profundo (abajo)
		Vector4(0.04f, 0.25f, 0.55f, 1.0f), // Azul eléctrico (centro)
		Vector4(0.10f, 0.85f, 0.95f, 1.0f)  // Cian hielo (arriba)
	);

	// Cubo "PLAY" en Z = 0.0f, Y = 15.0f (en la línea exacta de tiro)
	PxTransform posePlay(PxVec3(0.0f, 15.0f, _playZ));
	_actorPlay = _physics->createRigidStatic(posePlay);
	PxShape* shapePlay = CreateShape(PxBoxGeometry(6.0f, 2.5f, 1.5f));
	_actorPlay->attachShape(*shapePlay);
	_scene->addActor(*_actorPlay);

	_renderPlay = new RenderItem(shapePlay, _actorPlay, Vector4(1.0f, 0.1f, 0.65f, 1.0f));
}

void MenuScene::desactivar()
{
	if (!_activa) return;
	_activa = false;
	cleanup();
	SetCameraLocked(false); // Desbloquea para que PinballScene coloque su cámara
}

void MenuScene::dispararProyectil()
{
	if (!_activa) return;

	Camera* cam = GetCamera();
	if (!cam) return;

	Vector3D<float> shootDir = cam->getDir();
	Vector3D<float> camPos = cam->getEye() + shootDir * 2.0f;

	// Igual que en Scene2, pero usando WITHOUT_GRAVITY para que no caiga antes de llegar al cubo
	// (Proyectile divide la velocidad por velSFactor = 10.0f, así que 350.0f -> 35.0f en escena)
	Proyectile* p = new Proyectile(
		camPos,
		shootDir * 350.0f,
		1.0f,  // Tamaño de la esfera
		1.0f,  // Masa
		Particle::TYPE::WITHOUT_GRAVITY,
		Particle::INTEGRER::EULER_SEMI,
		Vector4(1.0f, 0.2f, 0.8f, 1.0f) // Rosa neón
	);

	_proyectiles.push_back(p);
}

void MenuScene::update(float t)
{
	if (!_activa) return;
	if (_fondo) _fondo->update(t);

	// Integramos los proyectiles y comprobamos si alguno alcanza la Z del cubo PLAY
	for (auto& p : _proyectiles) {
		if (!p) continue;
		p->integrateEulerSemi(t);

		// Como el disparo sale de Z = 43 y el cubo está en Z = 0 (cara frontal en Z = 1.5):
		if (p->getPos().getZ() <= _playZ + 1.5f) {
			_iniciarPinball = true;
			return;
		}
	}
}

void MenuScene::mouseClick(int button, int state, int x, int y)
{
	PX_UNUSED(x);
	PX_UNUSED(y);
	if (!_activa) return;

	if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
		dispararProyectil();
	}
}

void MenuScene::cleanup()
{
	for (auto& p : _proyectiles) {
		delete p;
		p = nullptr;
	}
	_proyectiles.clear();

	if (_renderPlay) {
		_renderPlay->release();
		_renderPlay = nullptr;
	}
	if (_actorPlay) {
		if (_scene) _scene->removeActor(*_actorPlay);
		_actorPlay->release();
		_actorPlay = nullptr;
	}

	delete _fondo;
	_fondo = nullptr;
}