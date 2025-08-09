// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.
#include "AcousticsMesh.h"

AcousticMesh::~AcousticMesh()
{
    TritonPreprocessor_AcousticMesh_Destroy(m_Handle);
}

TUniquePtr<AcousticMesh> AcousticMesh::Create()
{
    auto instance = TUniquePtr<AcousticMesh>(new AcousticMesh());
    if (!instance->Initialize())
    {
        instance.Reset();
    }
    return instance;
}

bool AcousticMesh::Add(
    ATKVectorF* vertices, int vertexCount, TritonAcousticMeshTriangleInformation* triangleInfos, int trianglesCount,
    MeshType type)
{
    // Remember if navigation mesh is added
    if (type == MeshTypeNavigation)
    {
        m_HasNavigationMesh = true;
    }

    return TritonPreprocessor_AcousticMesh_Add(m_Handle, vertices, vertexCount, triangleInfos, trianglesCount, type);
}

const TritonObject& AcousticMesh::GetHandle() const
{
    return m_Handle;
}

bool AcousticMesh::Initialize()
{
    return TritonPreprocessor_AcousticMesh_Create(&m_Handle);
}
