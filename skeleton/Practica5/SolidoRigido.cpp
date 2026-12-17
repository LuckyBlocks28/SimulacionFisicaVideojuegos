#include "SolidoRigido.h"

SolidoRigido::SolidoRigido(PxRigidActor* actor, RenderItem* renderItem, const std::string& nombre, float vidaMax)
{
	_actor = actor;
	_renderItem = renderItem;
	_nombre = nombre;
	_vida = 0.0f;
	_vidaMax = vidaMax;
}

SolidoRigido::~SolidoRigido()
{
	if (_renderItem != nullptr) {
		_renderItem->release();
		_renderItem = nullptr;
	}
	if (_actor != nullptr) {
		_actor->release();
		_actor = nullptr;
	}
}

void SolidoRigido::aplicarParPuro(Vector3 par)
{
	PxRigidDynamic* d = comprobarDinamico();
	if (d) d->addTorque(par);
}

void SolidoRigido::bloquearTraslacion()
{
	PxRigidDynamic* d = comprobarDinamico();
	if (d) d->setRigidDynamicLockFlags(PxRigidDynamicLockFlag::eLOCK_LINEAR_X | PxRigidDynamicLockFlag::eLOCK_LINEAR_Y | PxRigidDynamicLockFlag::eLOCK_LINEAR_Z);
}

Vector3 SolidoRigido::calcularInerciaCaja(float masa, Vector3 mitades)
{
	// TODO Actividad 2: usa la formula del cuboide solido del Anexo (a partir de las semi-medidas "mitades") para
	// devolver el tensor de inercia (Ix,Iy,Iz). De momento devuelve un valor cualquiera para que compile.
	float x2 = mitades.x * mitades.x;
	float y2 = mitades.y * mitades.y;
	float z2 = mitades.z * mitades.z;
	
	float factor = (1.0f / 3.0f) * masa;
	
	float Ixx = factor * (z2 + y2);
	float Iyy = factor * (x2 + z2);
	float Izz = factor * (x2 + y2);

	return Vector3(Ixx, Iyy, Izz);
	//return Vector3(1.0f, 1.0f, 1.0f);
}
