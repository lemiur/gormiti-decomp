// Reference: Bullet Physics 2.74 (bulletphysics/bullet3 git 3317f172) src/BulletDynamics/Dynamics/btContinuousDynamicsWorld.cpp
/*
Bullet Continuous Collision Detection and Physics Library
Copyright (c) 2003-2007 Erwin Coumans  http://continuousphysics.com/Bullet/

This software is provided 'as-is', without any express or implied warranty.
In no event will the authors be held liable for any damages arising from the use of this software.
Permission is granted to anyone to use this software for any purpose, 
including commercial applications, and to alter it and redistribute it freely, 
subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
*/


#include "BulletDynamics/Dynamics/btContinuousDynamicsWorld.h"
#include "LinearMath/btQuickprof.h"

//collision detection
#include "BulletCollision/CollisionDispatch/btCollisionDispatcher.h"
#include "BulletCollision/BroadphaseCollision/btSimpleBroadphase.h"
#include "BulletCollision/CollisionShapes/btCollisionShape.h"
#include "BulletCollision/CollisionDispatch/btSimulationIslandManager.h"

//rigidbody & constraints
#include "BulletDynamics/Dynamics/btRigidBody.h"
#include "BulletDynamics/ConstraintSolver/btSequentialImpulseConstraintSolver.h"
#include "BulletDynamics/ConstraintSolver/btContactSolverInfo.h"
#include "BulletDynamics/ConstraintSolver/btTypedConstraint.h"



#include <stdio.h>

// The unit's only code in retail is the weak copies of btDiscreteDynamicsWorld::updateVehicles and
// ::setNumTasks that this class's vtable references. The constructor, internalSingleStepSimulation,
// calculateTimeOfImpacts and updateTemporalAabbs are listed UNUSED in the map; they are declared in the
// header only (dead-stripped, and nothing in this unit's layout needs their bodies).

// The map lists it UNUSED in btContinuousDynamicsWorld.obj; it is the class's first non-inline virtual, so
// this unit emits the vtable, and with it the weak copies above.
btContinuousDynamicsWorld::~btContinuousDynamicsWorld()
{
} // no copy in retail (dead-stripped)
