#include "TunelVientoPinball.h"

TunelVientoPinball::TunelVientoPinball(
	PxPhysics* physics,
	PxScene* scene,
	const PxVec3& puntoEntrada,
	const PxVec3& puntoSalida,
	float profundidadZ,
	const Vector3& velSalida,
	const Vector4& colorEntrada,
	const Vector4& colorSalida
)
	: ObjetoPinball("tunel_viento"),
	_entrada(puntoEntrada),
	_salida(puntoSalida),
	_mitades(Vector3(1.6f, 1.6f, 1.5f)),
	_profundidadZ(profundidadZ),
	_velSalida(velSalida),
	_vientoEntrarZ(Vector3(0.0f, 0.0f, -45.0f)),
	_vientoViaje(Vector3(0.0f, 0.0f, 0.0f)),
	_vientoSalirZ(Vector3(0.0f, 0.0f, 45.0f)),
	_colorEntrada(colorEntrada),
	_colorSalida(colorSalida)
{
	// Actor invisible en la entrada (sin shape ni cubo visual)
	PxTransform poseEntrada(puntoEntrada, PxQuat(PxIdentity));
	PxRigidStatic* actor = physics->createRigidStatic(poseEntrada);
	scene->addActor(*actor);

	_solido = new SolidoRigido(actor, nullptr, "tunel_viento");
	_solido->getActor()->userData = this;

	// Inicializar los torbellinos de partículas en entrada y salida
	inicializarTorbellinos();
}

TunelVientoPinball::~TunelVientoPinball()
{
	// Primero los sistemas de partículas (liberan sus partículas y sus Emissor con su CilinderGeometry)
	if (_psEntrada) { delete _psEntrada; _psEntrada = nullptr; }
	if (_psSalida) { delete _psSalida;  _psSalida = nullptr; }

	// Luego los sistemas de fuerzas (liberan _torbellinoEntrada / _torbellinoSalida y su propia CilinderGeometry)
	if (_fsEntrada) { delete _fsEntrada; _fsEntrada = nullptr; _torbellinoEntrada = nullptr; }
	if (_fsSalida) { delete _fsSalida;  _fsSalida = nullptr;  _torbellinoSalida = nullptr; }
}

void TunelVientoPinball::onCollision(ObjetoPinball* otro)
{
	if (otro && otro->getTipo() == "pelota") {
		_pelota = otro;
	}
}

void TunelVientoPinball::update(float t)
{
	ObjetoPinball::update(t);

	ObjetoPinball::update(t);

	// Los sistemas de fuerzas aplican el torbellino sobre las partículas
	if (_fsEntrada) _fsEntrada->update(t);
	if (_fsSalida)  _fsSalida->update(t);

	// Los sistemas de partículas actualizan sus Emissor e integran las partículas
	if (_psEntrada) _psEntrada->update(t);
	if (_psSalida)  _psSalida->update(t);

	if (!_pelota) return;

	if (_cooldown > 0.0f) {
		_cooldown -= t;
	}

	PxRigidDynamic* d = _pelota->getSolido()->comprobarDinamico();
	if (!d) return;

	PxVec3 p = _pelota->getSolido()->getPosicion();

	switch (_estado)
	{
	case EstadoTunel::INACTIVO:
	{
		if (_cooldown > 0.0f) return;

		bool enEntrada =
			(p.x >= _entrada.x - _mitades.x && p.x <= _entrada.x + _mitades.x) &&
			(p.y >= _entrada.y - _mitades.y && p.y <= _entrada.y + _mitades.y) &&
			(p.z >= -1.0f && p.z <= 1.0f);

		if (enEntrada) {
			if (_onEnter) {
				_onEnter(); 
			}

			d->wakeUp();
			d->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_Z, false);
			d->setActorFlag(PxActorFlag::eDISABLE_GRAVITY, true);

			// Desactivar colisiones de la pelota (requiere shape exclusiva en PelotaPinball)
			PxShape* shapePelota = nullptr;
			if (d->getShapes(&shapePelota, 1) > 0 && shapePelota) {
				shapePelota->setFlag(PxShapeFlag::eSIMULATION_SHAPE, false);
			}

			// Frenamos la inercia en XY antes de meterla en Z
			d->setLinearVelocity(PxVec3(0.0f, 0.0f, 0.0f));
			_estado = EstadoTunel::ENTRANDO_Z;
		}
		break;
	}

	case EstadoTunel::ENTRANDO_Z:
		// Quitar _onEnter() de aquí
		d->wakeUp();
		_vientoEntrarZ.updateForce(_pelota->getSolido());
		if (p.z <= _profundidadZ) {
			d->setLinearVelocity(PxVec3(0.0f, 0.0f, 0.0f));
			_estado = EstadoTunel::VIAJANDO;
		}
		break;

	case EstadoTunel::VIAJANDO:
	{
		d->wakeUp();

		// Vector directo desde la posición actual de la pelota hasta la salida (en XY)
		PxVec3 dir(_salida.x - p.x, _salida.y - p.y, 0.0f);
		float dist = dir.magnitude();

		if (dist <= 1.2f) {
			// Llegó a la salida: colocamos exacta en XY y pasamos a sacarla en Z
			PxTransform pose = d->getGlobalPose();
			pose.p.x = _salida.x;
			pose.p.y = _salida.y;
			d->setGlobalPose(pose);

			d->setLinearVelocity(PxVec3(0.0f, 0.0f, 0.0f));
			_estado = EstadoTunel::SALIENDO_Z;
		}
		else {
			dir.normalize();
			_vientoViaje.setVelocidad(dir * 70.0f);
			_vientoViaje.updateForce(_pelota->getSolido());
		}
		break;
	}

	case EstadoTunel::SALIENDO_Z:
		d->wakeUp();
		_vientoSalirZ.updateForce(_pelota->getSolido());
		if (p.z >= 0.0f) {
			// Colocamos exacta en Z = 0
			PxTransform pose = d->getGlobalPose();
			pose.p.z = 0.0f;
			d->setGlobalPose(pose);

			// Reactivamos colisiones de la pelota
			PxShape* shapePelota = nullptr;
			if (d->getShapes(&shapePelota, 1) > 0 && shapePelota) {
				shapePelota->setFlag(PxShapeFlag::eSIMULATION_SHAPE, true);
			}

			d->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_Z, true);
			d->setActorFlag(PxActorFlag::eDISABLE_GRAVITY, false);

			// Aplicamos el empujón de salida configurado
			d->setLinearVelocity(_velSalida);

			_cooldown = 0.5f;
			_estado = EstadoTunel::INACTIVO;
		}
		break;
	}
}

void TunelVientoPinball::inicializarTorbellinos()
{
	Vector3D<float> posIn(_entrada.x, _entrada.y, _entrada.z);
	Vector3D<float> posOut(_salida.x, _salida.y, _salida.z);
	Vector3D<float> dirAfuera(0.0f, 0.0f, 1.0f);

	//Sistemas de partículas (bounds ajustados al tablero)
	_psEntrada = new ParticleSystem(
		Vector3D<float>(0.0f, 0.0f, 0.0f),
		Vector3D<float>(_entrada.x - 4.0f, _entrada.y - 4.0f, -5.0f),
		Vector3D<float>(_entrada.x + 4.0f, _entrada.y + 4.0f, 8.0f),
		Particle::TYPE::WITHOUT_GRAVITY
	);
	_fsEntrada = new ForceSystem(_psEntrada);

	_psSalida = new ParticleSystem(
		Vector3D<float>(0.0f, 0.0f, 0.0f),
		Vector3D<float>(_salida.x - 4.0f, _salida.y - 4.0f, -5.0f),
		Vector3D<float>(_salida.x + 4.0f, _salida.y + 4.0f, 8.0f),
		Particle::TYPE::WITHOUT_GRAVITY
	);
	_fsSalida = new ForceSystem(_psSalida);

	// Emisores de partículas establecidos (al estilo Scene4)
	float pSize = 0.18f;
	float lifeT = 1.0f;
	float freq = 45.0f;

	Emissor* emissorEntrada = new Emissor(
		_psEntrada,
		posIn,
		dirAfuera,
		new CilinderGeometry(posIn, dirAfuera, 0.6f, 1.5f, 1.2f),
		pSize,
		lifeT,
		_colorEntrada,
		0.0f, 0.5f, // velocidad inicial baja para que el torbellino las atrape enseguida
		0.5f, 0.15f,
		freq,
		true,
		Emissor::DENSITYFUNTION::UNIFORM
	);
	emissorEntrada->setColorGradient(
		Vector4(0.1f, 0.9f, 1.0f, 1.0f), // Color al nacer (cian)
		Vector4(0.0f, 0.1f, 0.8f, 1.0f)  // Color al morir (azul oscuro)
	);

	_psEntrada->addEmissor(emissorEntrada);

	Emissor* emissorSalida = new Emissor(
		_psSalida,
		posOut,
		dirAfuera,
		new CilinderGeometry(posOut, dirAfuera, 0.6f, 1.5f, 1.2f),
		pSize,
		lifeT,
		_colorSalida,
		0.0f, 0.5f,
		0.5f, 0.15f,
		freq,
		true,
		Emissor::DENSITYFUNTION::UNIFORM
	);

	emissorSalida->setColorGradient(
		Vector4(1.0f, 1.0f, 0.2f, 1.0f), // Color al nacer (amarillo)
		Vector4(0.1f, 0.9f, 0.2f, 1.0f)  // Color al morir (verde)
	);
	_psSalida->addEmissor(emissorSalida);

	// Emisores de fuerza de torbellino (con geometrías independientes para evitar double delete)
	_torbellinoEntrada = new TyphoonForceEmissor(
		posIn,
		dirAfuera,
		new CilinderGeometry(posIn, dirAfuera, 0.6f, 5.0f, 1.8f),
		0.35f, 1.2f, 0.0f, true
	);
	_fsEntrada->addForceEmmiter(_torbellinoEntrada);

	_torbellinoSalida = new TyphoonForceEmissor(
		posOut,
		dirAfuera,
		new CilinderGeometry(posOut, dirAfuera, 0.6f, 5.0f, 1.8f),
		0.35f, 1.2f, 0.0f, true
	);
	_fsSalida->addForceEmmiter(_torbellinoSalida);
}
