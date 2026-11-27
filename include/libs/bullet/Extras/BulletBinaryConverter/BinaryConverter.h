// Climax's Bullet shape converter (libBulletBinConverter): no public source exists; reconstructed from the target
// and this game's DWARF (declaration file and lines of BulletObjectsHandler, member layout of
// BulletBinaryConverter). Member functions are declared in the order of their definitions in BinaryConverter.cpp
// (the link maps). Parameter names the DWARF does not record are invented, and so are the return types of the
// functions the Final link dropped (load, the write functions, save).
#ifndef BINARY_CONVERTER_H
#define BINARY_CONVERTER_H

#include "btBulletDynamicsCommon.h"
#include "BulletCollision/CollisionShapes/btShapeHull.h"

class btGImpactMeshShape;
class btGImpactCompoundShape;
struct RwChunkHeaderInfo;

// The identifier that follows the RenderWare chunk header of a converter stream. The name is the Debug build's
// assertion text in BulletBinaryConverter::read; that it is a macro is unconfirmed.
#define BulletBinaryLoaderID 616

// Receives the shapes a BulletBinaryConverter reads, and its messages.
class BulletObjectsHandler
{
public:
	virtual void ShapeAdded(btCollisionShape* shape, const btVector3& localScaling, const btTransform& transform) {}
	virtual void PrintMessage(const char* message) {}
};

// Reads (and, in tools, writes) a stream of Bullet collision shapes from a binary buffer. The data is big-endian
// on disc as on the Wii; the reader still runs every value through the byte-order reversal.
class BulletBinaryConverter
{
	char* m_filename;
	char* m_currentBuffer;
	unsigned long m_currentBufferSize;
	unsigned long m_currentBufferCapacity;
	BulletObjectsHandler* m_objHandler;

public:
	BulletBinaryConverter(BulletObjectsHandler* objHandler);
	virtual ~BulletBinaryConverter();

	bool load(const char* filename);
	bool loadFromMemory(const char* data, unsigned long size);

	btMatrix3x3 readMatrix();
	btTransform readTransform();
	btVector3 readVector3();
	btCollisionShape* readCapsuleShape();
	btCollisionShape* readPlaneShape();
	btCollisionShape* readCylinderShape();
	btCollisionShape* readBoxShape();
	btCollisionShape* readSphereShape();
	btCollisionShape* readGimpactMeshShape();
	btConvexHullShape* readConvexHullShape();
	btBvhTriangleMeshShape* readTriMesh();
	btStridingMeshInterface* readStridingMesh();
	float readFloat();
	short readShort();
	int readInt();
	void readBuff(char* dst, unsigned long readSize);
	void skipRwHeader();
	void reset();
	btGImpactCompoundShape* readGimpactCompaundShape();
	btCompoundShape* readCompaundShape();
	btCollisionShape* readCollisionShape();
	bool read(const char* buffer, unsigned long size);

	void write(float value);
	void write(int value);
	void write(unsigned int value);
	void write(char value);
	void write(short value);
	void write(char* buffer, unsigned long size);
	void write(const btMatrix3x3& matrix);
	void write(const btTransform& transform);
	void write(const btVector3& vector);
	void write(const btStaticPlaneShape* shape);
	void write(const btSphereShape* shape);
	void write(const btBoxShape* shape);
	void write(const btCylinderShape* shape);
	void write(const btCapsuleShape* shape, const btVector3& localScaling);
	void write(const btBvhTriangleMeshShape* shape);
	void write(const btTriangleMeshShape* shape);
	void write(const btConvexHullShape* shape);
	void write(const RwChunkHeaderInfo* header);
	void write(const btCompoundShape* shape);
	void write(const btStridingMeshInterface* meshInterface);
	void write(const btGImpactMeshShape* shape);
	void write(const btGImpactCompoundShape* shape);
	void write(const btCollisionShape* shape);
	bool save(const char* filename, btDynamicsWorld* world);
	// writeBufferToFile(FILE*) (dropped by the Final link) waits for FILE in the project's <stdio.h>.
};

#endif
