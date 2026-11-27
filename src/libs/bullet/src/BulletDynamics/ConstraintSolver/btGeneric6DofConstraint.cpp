// Reference: Bullet Physics 2.74 (bulletphysics/bullet3 git 3317f172) src/BulletDynamics/ConstraintSolver/btGeneric6DofConstraint.cpp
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
/*
2007-09-09
Refactored by Francisco Le?n
email: projectileman@yahoo.com
http://gimpact.sf.net
*/

#include "BulletDynamics/ConstraintSolver/btGeneric6DofConstraint.h"
#include "BulletDynamics/Dynamics/btRigidBody.h"
#include "LinearMath/btTransformUtil.h"
#include <new>

// The unit's only code in retail is getAngle. Every other function of the file (the constructors,
// btGetMatrixElem, matrixToEulerXYZ, the limit motors' testLimitValue, solveAngularLimits and
// solveLinearAxis, and the constraint's Jacobian, getInfo, limit and solver methods) is listed UNUSED in the
// map; the members are declared in the header only (dead-stripped, and nothing in this unit's layout needs
// their bodies).

//-----------------------------------------------------------------------------

// 0x8044A850
btScalar btGeneric6DofConstraint::getAngle(int axis_index) const
{
	return m_calculatedAxisAngleDiff[axis_index];
}
