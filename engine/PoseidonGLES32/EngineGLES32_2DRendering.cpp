#include <PoseidonGLES32/EngineGLES32.hpp>
#include <PoseidonGLES32/GLES32BindCache.hpp>
#include <PoseidonGLES32/TextureGLES32.hpp>

#include <Poseidon/Graphics/Core/GLIndexBuffer.hpp>
#include <PoseidonGLES32/GLVertexAttribLayouts.hpp>

#include <PoseidonGLES32/GLESCompat.hpp>

void EngineGLES32::CreateTextBank()
{
    _textBank = new TextBankGLES32(this);
}

void EngineGLES32::CreateVB()
{
    if (!_glContext)
        return;

    // Pre-allocate a ring of VAO+VBO+IBO triples so SubmitPending2DBatch can rotate
    // buffers without glBufferData(..., nullptr) orphaning or Packing allocations stalls.
    glGenBuffers(kStreamRingSize, _vboRing);
    glGenBuffers(kStreamRingSize, _iboRing);
    glGenVertexArrays(kStreamRingSize, _vaoScreenRing);
    glGenVertexArrays(1, &_vaoMesh);

    for (int i = 0; i < kStreamRingSize; ++i)
    {
        GLES32Bind::Vao(_vaoScreenRing[i]);
        glBindBuffer(GL_ARRAY_BUFFER, _vboRing[i]);
        glBufferData(GL_ARRAY_BUFFER, MeshBufferLength * sizeof(TLVertex), nullptr, GL_DYNAMIC_DRAW);
        Poseidon::render::ibo::BindOnActiveVao(_iboRing[i]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, IndexBufferLength * sizeof(WORD), nullptr, GL_DYNAMIC_DRAW);

        Poseidon::render::vao::SetupTLVertexLayout();
    }

    _streamRingIdx = 0;
    _vbo = _vboRing[0];
    _ibo = _iboRing[0];
    _vaoScreen = _vaoScreenRing[0];

    // vao for 3d mesh rendering (vsTransform).
    // reads tlvertex data but interprets it as svertex (pos, norm, uv).
    // the normal slot reads rhw, color, and specular as three floats, which
    // matches the D3D11 garbage-read behavior.
    GLES32Bind::Vao(_vaoMesh);
    glBindBuffer(GL_ARRAY_BUFFER, _vboRing[0]);
    Poseidon::render::ibo::BindOnActiveVao(_iboRing[0]);

    Poseidon::render::vao::SetupSVertexLayout();

    GLES32Bind::Vao(0);

    _queueNo._vertexBufferUsed = 0;
    _queueNo._indexBufferUsed = 0;
}

void EngineGLES32::DestroyVB()
{
    if (_iboRing[0])
    {
        glDeleteBuffers(kStreamRingSize, _iboRing);
        for (int i = 0; i < kStreamRingSize; ++i)
            _iboRing[i] = 0;
    }
    _ibo = 0;

    if (_vboRing[0])
    {
        glDeleteBuffers(kStreamRingSize, _vboRing);
        for (int i = 0; i < kStreamRingSize; ++i)
            _vboRing[i] = 0;
    }
    _vbo = 0;

    if (_vaoScreenRing[0])
    {
        for (int i = 0; i < kStreamRingSize; ++i)
        {
            if (_vaoScreenRing[i])
            {
                GLES32Bind::OnVaoDeleted(_vaoScreenRing[i]);
                glDeleteVertexArrays(1, &_vaoScreenRing[i]);
                _vaoScreenRing[i] = 0;
            }
        }
    }
    _vaoScreen = 0;
    _streamRingIdx = 0;
    if (_vaoMesh)
    {
        GLES32Bind::OnVaoDeleted(_vaoMesh);
        glDeleteVertexArrays(1, &_vaoMesh);
        _vaoMesh = 0;
    }
    _lastQueueSource = nullptr;
}

void EngineGLES32::CreateVBTL() {}
void EngineGLES32::DestroyVBTL() {}

void EngineGLES32::RestoreVB() {}
