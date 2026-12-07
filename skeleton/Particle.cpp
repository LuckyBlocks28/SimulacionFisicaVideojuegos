#include "Particle.h"

Particle::Particle()
	: pose(physx::PxTransform(physx::PxVec3(0, 0, 0))),
	antPos(physx::PxTransform(physx::PxVec3(0, 0, 0))),
	ogPos(0, 0, 0), vel(0, 0, 0), acc(0.0f, -9.8f, 0.0f),
	summatoryForce(0.0f, 0.0f, 0.0f), damping(0.99f), real_Mass(1.0f),
	active(false), firstMove(true), remainingLife(0.0f),
	renderItem(nullptr), m_type(TYPE::STATIC),m_integrer(INTEGRER::EULER_SEMI)
{
}

Particle::Particle(Vector3D<float> p, Vector3D<float> v, float size, float mass, TYPE type,INTEGRER intg, Vector4 color)
	: pose(physx::PxTransform(p)), antPos(physx::PxTransform(p)),
	ogPos(p), vel(v), acc(0.0f, -9.8f, 0.0f),
	summatoryForce(0.0f, 0.0f, 0.0f), damping(0.99f), real_Mass(mass),
	active(true), firstMove(true), renderItem(nullptr),
	m_type(type), remainingLife(5.0f),m_integrer(intg)
{
	physx::PxShape* shape = CreateShape(physx::PxSphereGeometry(size));
	renderItem = new RenderItem(shape, &pose, color);
}

Particle::~Particle()
{
	if (renderItem) {

		renderItem->release();

		renderItem = nullptr;

	}
}
void Particle::integrateEuler(float t)
{
	firstMove = false;
	pose.p += vel * t;
	vel += acc * t;

}


void Particle::integrateVerlet(float t)
{
	if (m_type == TYPE::STATIC || t <= 0.0f) return;

	Vector3D<float> effectiveAcc = computeEffectiveAcceleration();

	if (firstMove) {
		// Guardamos x(0) en antPos antes de mover la partícula
		antPos = pose;

		// Primer paso usando cinemática (Taylor de 2º orden): x(1) = x(0) + v*dt + 0.5*a*dt^2
		pose.p += (vel * t) + (effectiveAcc * 0.5f * t * t);

		// Actualizamos velocidad por si otro sistema consulta getVel()
		vel += effectiveAcc * t;
		firstMove = false;
	}
	else {
		physx::PxVec3 currentPos = pose.p;

		// Fórmula de Verlet: x(t + dt) = 2*x(t) - x(t - dt) + (F/m) * dt^2
		pose.p = (currentPos * 2.0f) - antPos.p + (effectiveAcc * t * t);

		antPos.p = currentPos;

		// Estimación de velocidad actual (útil para colisiones o getVel())
		vel = (pose.p - antPos.p) / t;
	}
}


void Particle::integrateEulerSemi(float t)
{
	if (m_type == TYPE::STATIC) return;

	Vector3D<float> effectiveAcc(0.0f, 0.0f, 0.0f);

	// MOVING y WITHOUT_GRAVITY reciben fuerzas externas
	if (m_type == TYPE::MOVING || m_type == TYPE::WITHOUT_GRAVITY) {
		float massFactor = (real_Mass > 0.0001f) ? (1.0f / real_Mass) : 1.0f;
		effectiveAcc += summatoryForce * massFactor;
	}

	// MOVING y WITHOUT_FORCE reciben gravedad
	if (m_type == TYPE::MOVING || m_type == TYPE::WITHOUT_FORCE) {
		effectiveAcc += acc;
	}

	vel += effectiveAcc * t;
	vel *= std::pow(damping, t);
	pose.p += vel * t;
}

void Particle::update(float dt)
{
	if (!active) return;
	if (m_type != TYPE::STATIC) {
		remainingLife -= dt;
		if (remainingLife <= 0.0f) {
			deactivate();
			return;
		}

		switch (m_integrer) {
		case INTEGRER::EULER:
			integrateEuler(dt);
				break;
		case INTEGRER::EULER_SEMI:
			integrateEulerSemi(dt);
			break;
		case INTEGRER::VERLET:
			integrateVerlet(dt);
			break;
		default:
			integrateEulerSemi(dt);
			break;
		}
		
	}

	// Resetear fuerzas acumuladas para el siguiente frame
	clearForce();
}
void Particle::setOriginalPosition()
{
	pose.p = physx::PxVec3(ogPos);
	antPos.p = physx::PxVec3(ogPos);
	firstMove = true;

}

void Particle::createRenderItem(float size, Vector4 color)
{
	if (!renderItem) {

		physx::PxShape* shape = CreateShape(physx::PxSphereGeometry(size));
		renderItem = new RenderItem(shape, &pose, color);

	}

}
void Particle::deactivate()
{
	// Mover lejos o desactivar el renderizado para que no se dibuje

	active = false;

	if (renderItem) {

		renderItem->release(); // Elimina el elemento de la escena de renderizado

		renderItem = nullptr;

	}
}
Vector3D<float> Particle::computeEffectiveAcceleration() const
{
	Vector3D<float> effectiveAcc(0.0f, 0.0f, 0.0f);

	// MOVING y WITHOUT_GRAVITY reciben fuerzas externas (F / m)
	if (m_type == TYPE::MOVING || m_type == TYPE::WITHOUT_GRAVITY) {
		float invMass = (real_Mass > 0.0001f) ? (1.0f / real_Mass) : 0.0f;
		effectiveAcc += (summatoryForce * invMass);
	}

	// MOVING y WITHOUT_FORCE reciben gravedad
	if (m_type == TYPE::MOVING || m_type == TYPE::WITHOUT_FORCE) {
		effectiveAcc += acc;
	}

	return effectiveAcc;
}