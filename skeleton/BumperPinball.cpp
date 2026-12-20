#include "BumperPinball.h"

PxQuat BumperPinball::crearQuatRotacionZ(float anguloGrados)
{
	// Conversión manual de grados a radianes
	const float PI = 3.14159265359f;
	float halfRad = (anguloGrados * PI / 180.0f) * 0.5f;

	// Cuaternión unitario hecho a mano para rotación sobre el eje Z (0, 0, 1):
	// q = (x, y, z, w) = (0, 0, sin(θ/2), cos(θ/2))
	float z = std::sin(halfRad);
	float w = std::cos(halfRad);

	return PxQuat(0.0f, 0.0f, z, w).getNormalized();
}

// --- Bumper CIRCULAR ---
BumperPinball::BumperPinball(PxPhysics* physics, PxScene* scene, const PxVec3& posicion, float radio, float fuerzaRebote, const Vector4& color)
	: ObjetoPinball("bumper_circular"),
	_forma(FormaBumper::CIRCULAR),
	_fuerzaRebote(fuerzaRebote)
{
	_materialElastico = physics->createMaterial(0.0f, 0.0f, 0.95f);

	PxTransform pose(posicion, PxQuat(PxIdentity));
	PxRigidStatic* actor = physics->createRigidStatic(pose);

	PxShape* shape = physics->createShape(PxSphereGeometry(radio), *_materialElastico);
	actor->attachShape(*shape);
	scene->addActor(*actor);

	_ri = new RenderItem(shape, actor, color); // <--- Guardar puntero en _ri
	_solido = new SolidoRigido(actor, _ri, "bumper_circular");
	_solido->getActor()->userData = this;

	inicializarExplosion(posicion);
}

// --- Bumper RECTANGULAR con cuaternión ---
BumperPinball::BumperPinball(PxPhysics* physics, PxScene* scene, const PxVec3& posicion, const Vector3& halfExtents, const PxQuat& rotacionManual, float fuerzaRebote, const Vector4& color)
	: ObjetoPinball("bumper_rectangular"),
	_forma(FormaBumper::RECTANGULAR),
	_fuerzaRebote(fuerzaRebote)
{
	_materialElastico = physics->createMaterial(0.0f, 0.0f, 0.95f);

	PxTransform pose(posicion, rotacionManual.getNormalized());
	PxRigidStatic* actor = physics->createRigidStatic(pose);

	PxShape* shape = physics->createShape(PxBoxGeometry(halfExtents), *_materialElastico);
	actor->attachShape(*shape);
	scene->addActor(*actor);

	_ri = new RenderItem(shape, actor, color); // <--- Guardar puntero en _ri
	_solido = new SolidoRigido(actor, _ri, "bumper_rectangular");
	_solido->getActor()->userData = this;

	inicializarExplosion(posicion);
}


BumperPinball::~BumperPinball()
{
	if (_forceSystem) {
		delete _forceSystem; // También libera _explosion
		_forceSystem = nullptr;
		_explosion = nullptr;
	}
	if (_particleSystem) {
		delete _particleSystem;
		_particleSystem = nullptr;
	}
	if (_materialElastico) {
		_materialElastico->release();
		_materialElastico = nullptr;
	}
}

void BumperPinball::update(float t)
{
	ObjetoPinball::update(t);

	// Aplicar rebote pendiente
	if (_pelotaARebotar) {
		_pelotaARebotar->wakeUp();
		_pelotaARebotar->setLinearVelocity(_velocidadPendiente);
		_pelotaARebotar = nullptr;
	}

	// Detonar la explosión de partículas si hubo colisión
	if (_detonarExplosion) {
		lanzarRafagaExplosion();
		_detonarExplosion = false;
	}

	// Actualizar fuerzas (explosión) y partículas
	if (_forceSystem) {
		_forceSystem->update(t);
	}
	if (_particleSystem) {
		_particleSystem->update(t);
	}

	// Actualizar gradiente de color multicolor
	if (_tiempoColor > 0.0f && _ri) {
		_tiempoColor -= t;
		if (_tiempoColor < 0.0f) _tiempoColor = 0.0f;

		_hue += _velocidadHue * t;
		if (_hue >= 360.0f) _hue -= 360.0f;

		_ri->color = hsvToRgb(_hue, 0.9f, 1.0f);
	}
}
void BumperPinball::onCollision(ObjetoPinball* otro)
{
	if (!otro || otro->getTipo() != "pelota") return;

	if (_onHit) {
		_onHit();
	}

	// Activar el ciclo multicolor cada vez que golpea la pelota
	_tiempoColor = _duracionColor;
	_detonarExplosion = true;

	PxRigidDynamic* actorPelota = otro->getSolido()->comprobarDinamico();
	if (!actorPelota) return;

	PxVec3 dirRebote;

	if (_forma == FormaBumper::CIRCULAR) {
		// En el circular, el rebote es radial: del centro del bumper hacia el centro de la pelota
		dirRebote = actorPelota->getGlobalPose().p - _solido->getActor()->getGlobalPose().p;
		dirRebote.z = 0.0f; // Mantener en el plano XY del tablero
	}
	else {
		// En el rectangular, usamos la normal local de la cara superior (+Y rotada por el cuaternión)
		// y decidimos el signo según en qué lado golpeó la pelota
		PxTransform poseBumper = _solido->getActor()->getGlobalPose();
		PxVec3 normalLocalY = poseBumper.q.rotate(PxVec3(0.0f, 1.0f, 0.0f));
		PxVec3 vectorHaciaPelota = actorPelota->getGlobalPose().p - poseBumper.p;

		if (vectorHaciaPelota.dot(normalLocalY) >= 0.0f) {
			dirRebote = normalLocalY;
		}
		else {
			dirRebote = -normalLocalY;
		}
		dirRebote.z = 0.0f;
	}

	if (dirRebote.magnitudeSquared() > 0.0001f) {
		dirRebote.normalize();
		_pelotaARebotar = actorPelota;
		_velocidadPendiente = dirRebote * _fuerzaRebote;
	}
}
Vector4 BumperPinball::hsvToRgb(float h, float s, float v)
{
	// Normalizar h al rango [0, 360)
	h = std::fmod(h, 360.0f);
	if (h < 0.0f) h += 360.0f;

	float c = v * s;
	float x = c * (1.0f - std::abs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
	float m = v - c;

	float r = 0.0f, g = 0.0f, b = 0.0f;
	if (h < 60.0f) { r = c; g = x; b = 0.0f; }
	else if (h < 120.0f) { r = x; g = c; b = 0.0f; }
	else if (h < 180.0f) { r = 0.0f; g = c; b = x; }
	else if (h < 240.0f) { r = 0.0f; g = x; b = c; }
	else if (h < 300.0f) { r = x; g = 0.0f; b = c; }
	else { r = c; g = 0.0f; b = x; }

	return Vector4(r + m, g + m, b + m, 1.0f);
}

void BumperPinball::inicializarExplosion(const PxVec3& posicion)
{
	Vector3D<float> pos(posicion.x, posicion.y, posicion.z);

	// Sistema de partículas centrado en el bumper
	_particleSystem = new ParticleSystem(
		Vector3D<float>(0.0f, -3.5f, 0.0f),       // Gravedad más suave para que floten más
		Vector3D<float>(-30.0f, -20.0f, -20.0f),
		Vector3D<float>(30.0f, 60.0f, 20.0f),
		Particle::TYPE::MOVING
	);

	_forceSystem = new ForceSystem(_particleSystem);

	// Emisor de explosión inactivo inicialmente (se detona al colisionar)
	_explosion = new ExplosionForceEmissor(
		pos,
		nullptr,
		1500.0f,   // K más baja -> expansión mucho más lenta y legible
		0.8f,      // tau más alta -> empuje más progresivo
		22.0f,     // radio de acción un poco mayor
		false
	);
	_forceSystem->addForceEmmiter(_explosion);
}
void BumperPinball::lanzarRafagaExplosion()
{
	if (!_particleSystem || !_explosion) return;

	PxVec3 centro = _solido->getActor()->getGlobalPose().p;

	static std::mt19937 rng(std::random_device{}());
	std::uniform_real_distribution<float> distAng(0.0f, 6.2831853f);
	std::uniform_real_distribution<float> distRadio(0.2f, 0.6f); // Dentro del bumper
	std::uniform_real_distribution<float> distColor(0.2f, 1.0f);

	const int numParticulas = 22;
	for (int i = 0; i < numParticulas; ++i) {
		float ang = distAng(rng);
		float r = distRadio(rng);

		// Nacen dentro del bumper en el plano XY
		Vector3D<float> posParticula(
			centro.x + std::cos(ang) * r,
			centro.y + std::sin(ang) * r,
			centro.z
		);

		Vector3D<float> velInicial(0.0f, 0.0f, 0.0f);
		Vector4 colorParticula(1.0f, distColor(rng), 0.1f, 1.0f); // Tonos fuego/amarillo-naranja

		_particleSystem->addParticle(
			posParticula,
			velInicial,
			_particleSystem->getParticleType(),
			_particleSystem->getParticleIntegrer(),
			1.0f,   // masa
			0.22f,  // tamaño
			1.1f,   // tiempo de vida (segundos)
			colorParticula
		);
	}

	// Detonamos la fuerza explosiva en el centro actual del bumper
	_explosion->explode(Vector3D<float>(centro.x, centro.y, centro.z));
}