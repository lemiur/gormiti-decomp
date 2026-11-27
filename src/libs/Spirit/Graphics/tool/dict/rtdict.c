// Reference: SHSM src/rwsdk/tool/dict/rtdict.c
/*
 * rtdict.c: the dictionary toolkit. A schema describes a kind of dictionary (its stream chunk IDs
 * and the callbacks that reference, name, stream and destroy its entries) and keeps the
 * dictionaries made with it; a dictionary holds entries found by name. RtDictSchemaCreateDict,
 * RtDictSchemaAddDict, RtDictSchemaRemoveDict, RtDictAddEntry, _rtDictSchemaInitDict and
 * _rtDictDestruct have no copy in the Final link: each is inlined into its callers (the Debug build
 * keeps them out of line). The other functions the header declares (RtDictSchemaForAllDictionaries,
 * RtDictForAllEntries, RtDictRemoveEntry, RtDictStreamWrite, RtDictStreamGetSize) are in no build
 * and are declared only. Parameter and local names follow this unit's DWARF (Final and Debug).
 */
#include <libs/Spirit/Graphics/include/wii/rpcriter.h>

/* The toolkit's error ID, which rpdbgerr.h's RWERROR stores in each error it raises. */
#define rwPLUGIN_ID rwID_DICTTOOLKIT

#include <libs/Spirit/Graphics/src/RwCore/plcore/badevice.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/babinary.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/baerr.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/balist.h>
#include <libs/Spirit/Graphics/src/RwCore/plcore/bastream.h>
#include <libs/Spirit/Graphics/include/wii/rpdbgerr.h>
#include <libs/Spirit/Graphics/tool/dict/rtdict.h>

/* The structure chunk of a streamed dictionary (a type of this unit, from its DWARF). */
typedef struct BinaryDict BinaryDict;
struct BinaryDict {
    RwUInt32 size;              /* 0x0: the number of entries that follow */
};

/* Sets up schema with an empty list of dictionaries and no current one (NULL on failure). */
RtDictSchema* RtDictSchemaInit(RtDictSchema* schema) {
    schema->dictionaries = _rwSListCreate(sizeof(RtDict*), rwMEMHINTDUR_GLOBAL | schema->dictChunkType);
    if (schema->dictionaries == NULL) {
        return NULL;
    }

    schema->current = NULL;

    return schema;
} // 0x8034F238

/* Releases schema's list of dictionaries; the dictionaries themselves must be destroyed first. */
RwBool RtDictSchemaDestruct(RtDictSchema* schema) {
    _rwSListDestroy(schema->dictionaries);

    return TRUE;
} // 0x8034F290

/* Adds dict to the dictionaries of schema (NULL on failure). */
RtDictSchema* RtDictSchemaAddDict(RtDictSchema* schema, RtDict* dict) {
    RtDict** placeInSchemaDictList;

    placeInSchemaDictList = _rwSListGetNewEntry(schema->dictionaries, rwMEMHINTDUR_EVENT | schema->dictChunkType);
    if (placeInSchemaDictList == NULL) {
        return NULL;
    }

    *placeInSchemaDictList = dict;

    return schema;
} // no copy in retail (dead-stripped or inlined)

/* Removes dict from the dictionaries of schema; the last dictionary of the list takes its place. */
RtDictSchema* RtDictSchemaRemoveDict(RtDictSchema* schema, RtDict* dict) {
    RtDict** current;
    RtDict** end;

    current = _rwSListGetBegin(schema->dictionaries);
    end = _rwSListGetEnd(schema->dictionaries);
    for (; current != end; current++) {
        if (dict == *current) {
            *current = *(RtDict**)_rwSListGetEntry(schema->dictionaries,
                                                   _rwSListGetNumEntries(schema->dictionaries) - 1);
            _rwSListDestroyEndEntries(schema->dictionaries, 1);
            break;
        }
    }

    return schema;
} // no copy in retail (dead-stripped or inlined)

/* Returns the current dictionary of schema. */
RtDict* RtDictSchemaGetCurrentDict(RtDictSchema* schema) {
    return schema->current;
} // 0x8034F2B8

/* Makes dict the current dictionary of schema. */
RtDictSchema* RtDictSchemaSetCurrentDict(RtDictSchema* schema, RtDict* dict) {
    schema->current = dict;

    return schema;
} // 0x8034F2C0

/*
 * Sets up dict as an empty dictionary of schema and adds it to the schema's dictionaries
 * (NULL on failure).
 */
RtDict* _rtDictSchemaInitDict(RtDictSchema* schema, RtDict* dict) {
    dict->entries = _rwSListCreate(sizeof(RtDictEntryType), rwMEMHINTDUR_EVENT | schema->dictChunkType);
    if (dict->entries == NULL) {
        return NULL;
    }

    dict->schema = schema;

    if (RtDictSchemaAddDict(schema, dict) == NULL) {
        _rwSListDestroy(dict->entries);
        return NULL;
    }

    return dict;
} // no copy in retail (dead-stripped or inlined)

/* Creates an empty dictionary of schema (NULL on failure). */
RtDict* RtDictSchemaCreateDict(RtDictSchema* schema) {
    RtDict* dict;
    RwUInt32 size;

    size = sizeof(RtDict);
    dict = RwMalloc(size, rwMEMHINTDUR_EVENT | schema->dictChunkType);
    if (dict == NULL) {
        RWERROR((E_RW_NOMEM, size));
        return NULL;
    }

    if (_rtDictSchemaInitDict(schema, dict) == NULL) {
        RwFree(dict);
        return NULL;
    }

    return dict;
} // no copy in retail (dead-stripped or inlined)

/* Adds entry to dict, which takes a reference to it. Returns the entry. */
RtDictEntryType RtDictAddEntry(RtDict* dict, RtDictEntryType entry) {
    RtDictEntryType* slot;

    slot = _rwSListGetNewEntry(dict->entries, rwMEMHINTDUR_EVENT | dict->schema->dictChunkType);
    *slot = entry;
    dict->schema->addRefCB(entry);

    return entry;
} // no copy in retail (dead-stripped or inlined)

/*
 * Returns the entry of dict named name (NULL if there is none). The Debug build keeps the list
 * position in a local `iter` whose DWARF type is another unit's two-pointer Iterator, and the entry
 * in a union `ptrDictEntry` declared in the loop body; the Final DWARF records neither (its loop
 * block is empty), and cur, end and entry hold the same values here.
 */
RtDictEntryType RtDictFindNamedEntry(RtDict* dict, const RwChar* name) {
    RtDictEntryType* cur;
    RtDictEntryType* end;
    // RULE-EXCEPTION: R30, entry is declared before getNameCB at function scope; declared in the loop body (the Debug build's scope) it takes another register than the target's
    RtDictEntryType entry;
    RtDictEntryGetNameCallBack* getNameCB;

    getNameCB = dict->schema->getNameCB;
    end = _rwSListGetEnd(dict->entries);
    cur = _rwSListGetBegin(dict->entries);
    for (; cur != end; cur++) {
        entry = *cur;

        if (rwstrcmp(getNameCB(entry), name) == 0) {
            return entry;
        }
    }

    return NULL;
} // 0x8034F2C8

/* Releases the dictionary's reference to each of its entries and its list of entries. */
RwBool _rtDictDestruct(RtDict* dict) {
    RtDictEntryType* cur;
    RtDictEntryType* end;

    end = _rwSListGetEnd(dict->entries);
    cur = _rwSListGetBegin(dict->entries);
    while (cur != end) {
        dict->schema->destroyCB(*cur++);
    }

    _rwSListDestroy(dict->entries);

    return TRUE;
} // no copy in retail (dead-stripped or inlined)

/*
 * Removes dict from its schema (clearing the schema's current dictionary if it is this one),
 * releases its entries and frees it.
 */
RwBool RtDictDestroy(RtDict* dict) {
    if (dict == dict->schema->current) {
        dict->schema->current = NULL;
    }

    RtDictSchemaRemoveDict(dict->schema, dict);
    _rtDictDestruct(dict);
    RwFree(dict);

    return TRUE;
} // 0x8034F360

/*
 * Reads a dictionary of schema from stream, after its chunk header: a structure chunk holding the
 * number of entries, then one chunk per entry. A stream older than the schema's compatibility
 * version is read by its compatibility callback. Returns the new dictionary (NULL on failure).
 */
RtDict* RtDictSchemaStreamReadDict(RtDictSchema* schema, RwStream* stream) {
    RwUInt32 size;
    RwUInt32 version;
    BinaryDict binDict;
    RtDict* dict;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }

    if (version < schema->compatibilityVersion) {
        return schema->streamReadCompatibilityCB(stream);
    }

    if (!RwStreamRead(stream, &binDict, size)) {
        return NULL;
    }
    RwMemNative32(&binDict, sizeof(binDict));

    dict = RtDictSchemaCreateDict(schema);
    if (dict == NULL) {
        return NULL;
    }

    while (binDict.size--) {
        RtDictEntryType entry;

        if (!RwStreamFindChunk(stream, schema->entryChunkType, &size, &version) ||
            (entry = schema->streamReadCB(stream)) == NULL) {
            RtDictDestroy(dict);
            return NULL;
        }

        /* The dictionary takes its own reference; release the one the read gave. */
        RtDictAddEntry(dict, entry);
        schema->destroyCB(entry);
    }

    return dict;
} // 0x8034F470
