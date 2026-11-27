// Climax's Bullet shape converter (libBulletBinConverter): no public source exists. Reconstructed from the target,
// this game's DWARF (Final and Debug builds: parameters, locals and the line of every instruction) and the link
// maps (definition order, and the functions the Final link dropped). The functions the Final link dropped and no
// live function inlines (load, readGimpactMeshShape, the write functions, save, writeBufferToFile) are declared only.
#include "libs/bullet/Extras/BulletBinaryConverter/BinaryConverter.h"
// After BinaryConverter.h: MWCC emits the vtables a unit owns in reverse order of their class definitions, and the
// target's .data holds BulletBinaryConverter's vtable after the Gimpact ones.
#include "BulletCollision/Gimpact/btGImpactShape.h"

#include <assert.h>
#include <string.h>

// Reverses the byte order of a 32-bit value.
// no copy in retail (inlined)
int IntReverseByteOrder(int i)
{
	unsigned char b1, b2, b3, b4;

	b1 = i & 255;
	b2 = (i >> 8) & 255;
	b3 = (i >> 16) & 255;
	b4 = (i >> 24) & 255;

	return ((int)b1 << 24) + ((int)b2 << 16) + ((int)b3 << 8) + b4;
}

// Reverses the byte order of a float.
// no copy in retail (inlined)
float FloatReverseByteOrder(float f)
{
	int* tmp = (int*)&f;
	int rtmp = IntReverseByteOrder(*tmp);
	return *(float*)&rtmp;
}

// 0x80451D7C
BulletBinaryConverter::BulletBinaryConverter(BulletObjectsHandler* objHandler)
	: m_currentBuffer(NULL), m_currentBufferCapacity(0), m_objHandler(objHandler)
{
}

// 0x80451D9C
BulletBinaryConverter::~BulletBinaryConverter()
{
}

// 0x80451DDC
bool BulletBinaryConverter::loadFromMemory(const char* data, unsigned long size)
{
	reset();
	return read(data, size);
}

// Reads a rotation matrix, row by row. The order in which the nine arguments are evaluated is unspecified: the
// Final build reads them in row order, the Debug build in reverse.
// no copy in retail (inlined)
btMatrix3x3 BulletBinaryConverter::readMatrix()
{
	return btMatrix3x3(readFloat(), readFloat(), readFloat(),
					   readFloat(), readFloat(), readFloat(),
					   readFloat(), readFloat(), readFloat());
}

// Reads a rotation matrix and an origin.
// no copy in retail (inlined)
btTransform BulletBinaryConverter::readTransform()
{
	btMatrix3x3 rot = readMatrix();
	btVector3 orig = readVector3();
	return btTransform(rot, orig);
}

// 0x80451E50
btVector3 BulletBinaryConverter::readVector3()
{
	btVector3 vect(0, 0, 0);
	vect.setX(readFloat());
	vect.setY(readFloat());
	vect.setZ(readFloat());

	return vect;
}

// 0x80452040
btCollisionShape* BulletBinaryConverter::readCapsuleShape()
{
	float radius = readFloat();
	float height = readFloat();
	return new btCapsuleShape(radius, height);
}

// 0x804521B8
btCollisionShape* BulletBinaryConverter::readPlaneShape()
{
	btVector3 normal = readVector3();
	float constant = readFloat();
	return new btStaticPlaneShape(normal, constant);
}

// 0x80452454
btCollisionShape* BulletBinaryConverter::readCylinderShape()
{
	float radius = readFloat();
	float height = readFloat();
	return new btCylinderShape(btVector3(radius, height, radius));
}

// 0x804525DC
btCollisionShape* BulletBinaryConverter::readBoxShape()
{
	btVector3 halfExt = readVector3();
	btBoxShape* shape = new btBoxShape(halfExt);
	return shape;
}

// 0x804528EC
btCollisionShape* BulletBinaryConverter::readSphereShape()
{
	float radius = readFloat();
	btSphereShape* shape = new btSphereShape(radius);
	return shape;
}

// 0x804529E8
btConvexHullShape* BulletBinaryConverter::readConvexHullShape()
{
	btConvexHullShape* hull = new btConvexHullShape();
	int numPoints = readInt();
	for (int i = 0; i < numPoints; i++)
	{
		hull->addPoint(readVector3());
	}
	return hull;
}

// 0x80452C9C
btBvhTriangleMeshShape* BulletBinaryConverter::readTriMesh()
{
	btStridingMeshInterface* meshInterface = readStridingMesh();
	btBvhTriangleMeshShape* shape = new btBvhTriangleMeshShape(meshInterface, true, true);
	return shape;
}

// 0x80452CEC
btStridingMeshInterface* BulletBinaryConverter::readStridingMesh()
{
	btTriangleIndexVertexArray* meshInterface = new btTriangleIndexVertexArray();
	int numSubParts = readInt();
	for (int i = 0; i < numSubParts; i++)
	{
		btIndexedMesh part;

		part.m_numVertices = readInt();
		part.m_numTriangles = readInt();
		part.m_indexType = (PHY_ScalarType)readInt();
		part.m_vertexStride = readInt();
		part.m_triangleIndexStride = readInt();

		unsigned char* vertexBase = new unsigned char[part.m_numVertices * part.m_vertexStride];
		part.m_vertexBase = vertexBase;
		for (int i = 0; i < part.m_numVertices; i++)
		{
			float* p = (float*)vertexBase;
			p[0] = readFloat();
			p[1] = readFloat();
			p[2] = readFloat();
			vertexBase += part.m_vertexStride;
		}

		unsigned char* indexBase = new unsigned char[part.m_numTriangles * part.m_triangleIndexStride];
		part.m_triangleIndexBase = indexBase;
		if (part.m_indexType == PHY_SHORT)
		{
			for (int i = 0; i < part.m_numTriangles; i++)
			{
				unsigned short* index = (unsigned short*)indexBase;
				index[0] = readShort();
				index[1] = readShort();
				index[2] = readShort();
				indexBase += part.m_triangleIndexStride;
			}
		}
		else
		{
			for (int i = 0; i < part.m_numTriangles; i++)
			{
				unsigned int* index = (unsigned int*)indexBase;
				index[0] = readInt();
				index[1] = readInt();
				index[2] = readInt();
				indexBase += part.m_triangleIndexStride;
			}
		}

		meshInterface->addIndexedMesh(part, part.m_indexType);
	}

	return meshInterface;
}

// Reads a float and reverses its byte order.
// no copy in retail (inlined)
float BulletBinaryConverter::readFloat()
{
	float value = 0.0f;
	readBuff((char*)&value, sizeof(float));

	value = FloatReverseByteOrder(value);

	return value;
}

// Reads a 16-bit value and reverses its byte order.
// no copy in retail (inlined)
short BulletBinaryConverter::readShort()
{
	short value = 0;
	readBuff((char*)&value, sizeof(short));

	value = ((value & 255) << 8) + ((value >> 8) & 255);

	return value;
}

// 0x80453688
int BulletBinaryConverter::readInt()
{
	int value = 0;
	readBuff((char*)&value, sizeof(int));

	value = IntReverseByteOrder(value);

	return value;
}

// Copies the next readSize bytes of the buffer to dst; past the end of the buffer it copies nothing and empties it.
// no copy in retail (inlined)
void BulletBinaryConverter::readBuff(char* dst, unsigned long readSize)
{
	if (m_currentBufferSize >= readSize)
	{
		memcpy(dst, m_currentBuffer, readSize);
		m_currentBuffer += readSize;
		m_currentBufferSize -= readSize;
	}
	else
	{
		m_currentBuffer += m_currentBufferSize;
		m_currentBufferSize = 0;
	}
}

// Skips the RenderWare chunk header in front of the shape data.
// no copy in retail (inlined)
void BulletBinaryConverter::skipRwHeader()
{
	m_currentBuffer += 20;
	m_currentBufferSize -= 20;
}

// Frees the buffer and forgets it.
// no copy in retail (inlined)
void BulletBinaryConverter::reset()
{
	if (m_currentBuffer)
	{
		delete[] m_currentBuffer;
	}
	m_currentBuffer = NULL;
	m_currentBufferSize = 0;
	m_currentBufferCapacity = 0;
}

// 0x80453720
btGImpactCompoundShape* BulletBinaryConverter::readGimpactCompaundShape()
{
	btGImpactCompoundShape* shape = new btGImpactCompoundShape();
	int numChildren = readInt();
	for (int i = 0; i < numChildren; i++)
	{
		btTransform chTransform = readTransform();
		btCollisionShape* chshape = readCollisionShape();
		if (chshape)
		{
			shape->addChildShape(chTransform, chshape);
		}
	}
	return shape;
}

// 0x804542D0
btCompoundShape* BulletBinaryConverter::readCompaundShape()
{
	btCompoundShape* shape = new btCompoundShape(true);
	int numChildren = readInt();
	for (int i = 0; i < numChildren; i++)
	{
		btTransform chTransform = readTransform();
		btCollisionShape* chshape = readCollisionShape();
		if (chshape)
		{
			shape->addChildShape(chTransform, chshape);
		}
	}
	return shape;
}

// 0x80454B40
btCollisionShape* BulletBinaryConverter::readCollisionShape()
{
	int shapeType = readInt();
	btVector3 localScaling = readVector3();
	btCollisionShape* shape = NULL;
	switch (shapeType)
	{
	case STATIC_PLANE_PROXYTYPE:
		shape = readPlaneShape();
		break;
	case BOX_SHAPE_PROXYTYPE:
		shape = readBoxShape();
		break;
	case SPHERE_SHAPE_PROXYTYPE:
		shape = readSphereShape();
		break;
	case CYLINDER_SHAPE_PROXYTYPE:
		shape = readCylinderShape();
		break;
	case CAPSULE_SHAPE_PROXYTYPE:
		shape = readCapsuleShape();
		break;
	case TRIANGLE_MESH_SHAPE_PROXYTYPE:
	case SCALED_TRIANGLE_MESH_SHAPE_PROXYTYPE:
		shape = readTriMesh();
		break;
	case CONVEX_HULL_SHAPE_PROXYTYPE:
		shape = readConvexHullShape();
		break;
	case COMPOUND_SHAPE_PROXYTYPE:
		shape = readCompaundShape();
		break;
	case GIMPACT_SHAPE_PROXYTYPE:
		{
			eGIMPACT_SHAPE_TYPE gimpshapeType = (eGIMPACT_SHAPE_TYPE)readInt();
			switch (gimpshapeType)
			{
			case CONST_GIMPACT_TRIMESH_SHAPE:
				shape = readTriMesh();
				break;
			case CONST_GIMPACT_COMPOUND_SHAPE:
				shape = readGimpactCompaundShape();
				break;
			}
		}
		break;
	}

	if (shape)
	{
		shape->setLocalScaling(localScaling);
	}

	return shape;
}

// 0x80454C8C
bool BulletBinaryConverter::read(const char* buffer, unsigned long size)
{
	reset();

	m_currentBuffer = (char*)buffer;
	m_currentBufferSize = size;

	skipRwHeader();
	int id = readInt();
	assert(id == BulletBinaryLoaderID); // Debug build: assertion at this point (Gormiti Debug)
	if (id == BulletBinaryLoaderID)
	{
		int collidersCnt = readInt();
		for (int i = 0; i < collidersCnt; i++)
		{
			btTransform transform = readTransform();
			btCollisionShape* shape = readCollisionShape();
			if (shape)
			{
				m_objHandler->ShapeAdded(shape, shape->getLocalScaling(), transform);
			}
		}
		return true;
	}
	return false;
}
