// Reference: Bullet Physics 2.74 (bulletphysics/bullet3 git 3317f172) src/BulletDynamics/ConstraintSolver/btContactConstraint.cpp
/*
Bullet Continuous Collision Detection and Physics Library
Copyright (c) 2003-2006 Erwin Coumans  http://continuousphysics.com/Bullet/

This software is provided 'as-is', without any express or implied warranty.
In no event will the authors be held liable for any damages arising from the use of this software.
Permission is granted to anyone to use this software for any purpose, 
including commercial applications, and to alter it and redistribute it freely, 
subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
*/


#include "BulletDynamics/ConstraintSolver/btContactConstraint.h"
#include "BulletDynamics/Dynamics/btRigidBody.h"
#include "LinearMath/btVector3.h"
#include "BulletDynamics/ConstraintSolver/btJacobianEntry.h"
#include "BulletDynamics/ConstraintSolver/btContactSolverInfo.h"
#include "LinearMath/btMinMax.h"
#include "BulletCollision/NarrowPhaseCollision/btManifoldPoint.h"

#define ASSERT2 btAssert

#define USE_INTERNAL_APPLY_IMPULSE 1

// The unit's only code in retail is the weak copy of btRigidBody::getVelocityInLocalPoint, with its
// constant. resolveSingleBilateral, resolveSingleCollision, resolveSingleFriction,
// resolveSingleCollisionCombined and resolveSingleFrictionEmpty are listed UNUSED in the map; they are
// declared in the header only (dead-stripped, and nothing in this unit's layout needs their bodies).
//
// The map lists resolveSingleFrictionOriginal UNUSED as well. Its body is kept: the compiler leaves its calls of
// getVelocityInLocalPoint out of line, and retail's weak copy in this unit comes from them.


btScalar resolveSingleFrictionOriginal(
	btRigidBody& body1,
	btRigidBody& body2,
	btManifoldPoint& contactPoint,
	const btContactSolverInfo& solverInfo);

btScalar resolveSingleFrictionOriginal(
	btRigidBody& body1,
	btRigidBody& body2,
	btManifoldPoint& contactPoint,
	const btContactSolverInfo& solverInfo)
{

	(void)solverInfo;

	const btVector3& pos1 = contactPoint.getPositionWorldOnA();
	const btVector3& pos2 = contactPoint.getPositionWorldOnB();

	btVector3 rel_pos1 = pos1 - body1.getCenterOfMassPosition(); 
	btVector3 rel_pos2 = pos2 - body2.getCenterOfMassPosition();
	
	btConstraintPersistentData* cpd = (btConstraintPersistentData*) contactPoint.m_userPersistentData;
	btAssert(cpd);

	btScalar combinedFriction = cpd->m_friction;
	
	btScalar limit = cpd->m_appliedImpulse * combinedFriction;
	//if (contactPoint.m_appliedImpulse>btScalar(0.))
	//friction
	{
		//apply friction in the 2 tangential directions
		
		{
			// 1st tangent
			btVector3 vel1 = body1.getVelocityInLocalPoint(rel_pos1);
			btVector3 vel2 = body2.getVelocityInLocalPoint(rel_pos2);
			btVector3 vel = vel1 - vel2;
			
			btScalar vrel = cpd->m_frictionWorldTangential0.dot(vel);

			// calculate j that moves us to zero relative velocity
			btScalar j = -vrel * cpd->m_jacDiagABInvTangent0;
			btScalar total = cpd->m_accumulatedTangentImpulse0 + j;
			btSetMin(total, limit);
			btSetMax(total, -limit);
			j = total - cpd->m_accumulatedTangentImpulse0;
			cpd->m_accumulatedTangentImpulse0 = total;
			body1.applyImpulse(j * cpd->m_frictionWorldTangential0, rel_pos1);
			body2.applyImpulse(j * -cpd->m_frictionWorldTangential0, rel_pos2);
		}

				
		{
			// 2nd tangent
			btVector3 vel1 = body1.getVelocityInLocalPoint(rel_pos1);
			btVector3 vel2 = body2.getVelocityInLocalPoint(rel_pos2);
			btVector3 vel = vel1 - vel2;

			btScalar vrel = cpd->m_frictionWorldTangential1.dot(vel);
			
			// calculate j that moves us to zero relative velocity
			btScalar j = -vrel * cpd->m_jacDiagABInvTangent1;
			btScalar total = cpd->m_accumulatedTangentImpulse1 + j;
			btSetMin(total, limit);
			btSetMax(total, -limit);
			j = total - cpd->m_accumulatedTangentImpulse1;
			cpd->m_accumulatedTangentImpulse1 = total;
			body1.applyImpulse(j * cpd->m_frictionWorldTangential1, rel_pos1);
			body2.applyImpulse(j * -cpd->m_frictionWorldTangential1, rel_pos2);
		}
	} 
	return cpd->m_appliedImpulse;
} // no copy in retail (dead-stripped)

