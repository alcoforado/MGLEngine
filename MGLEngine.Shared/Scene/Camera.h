#pragma once
#include <glm/glm.hpp>
#include <MGLEngine.Shared/Events/EventSource.h>



class Camera 
{
public:
	
private:
	struct SphericCoordinate
	{
		double dr;
		double dPhi;
		double cos_dphi;
		double sin_dphi;
		glm::dvec3 lockPoint;
	};

	SphericCoordinate _sphere;
	glm::dvec3 _down, _right, _depth,_pos;
	double _theta, _alpha, _n, _f;
	glm::mat4 _NdcProj;
	glm::mat4 _PerspectiveProjection;
	EventSource<Camera> _CameraChangeEmitter;
	const glm::mat4& ComputeProjection();
	void CameraChanged();
public:

	Camera(float cameraLensTotalAngle, float x_yRatio, float nearClipPlane, float farClipPlane);
	Camera();
	void SetCamera(glm::dvec3 pos, glm::dvec3 ptToLookAt, glm::dvec3 up);
	void Resize(float x_yRatio);
	void SetLens(double cameraLensTotalAngle, double x_yRatio, double nearClipPlane, double farClipPlane);
	void SetSphericLockMode(glm::vec3 pointLock, float dr, float dPhi);
	void SphericGoNear();
	void SphericGoFar();
	void SphericGoDown();
	void SphericGoUp();
	void SphericGoRight();
	void SphericGoLeft();

	const glm::mat4& GetProjection() const { return _NdcProj; }
	const glm::dvec3& Pos() const { return _pos; }
	const glm::dvec3& LookAt() const { return _depth; }
	IObservable<Camera>& GetEmitter() { return _CameraChangeEmitter; }


};
