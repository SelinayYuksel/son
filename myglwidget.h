#ifndef MYGLWIDGET_H
#define MYGLWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QKeyEvent>
#include <QMatrix4x4>
#include <QVector3D>
#include <QStringList>
#include <vector>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPoint>
#include <QOpenGLTexture>
#include <QImage>
#include <QFileInfo>
#include <QDir>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

struct MeshData
{
    std::vector<float> vertices;
    std::vector<float> normals;
    std::vector<float> texCoords;

    int vertexCount = 0;
    bool ready = false;

    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint NBO = 0;
    GLuint TBO = 0;

    QVector3D minBound;
    QVector3D maxBound;
    QVector3D center;
    QMatrix4x4 nodeTransform;

    QVector3D materialBaseColor = QVector3D(1.0f, 1.0f, 1.0f);

    QString baseColorTexturePath;
    QOpenGLTexture *baseColorTexture = nullptr;
};

class MyGLWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT

public:
    explicit MyGLWidget(QWidget *parent = nullptr);
    ~MyGLWidget();

    bool loadModel(const QString &fullModelPath);
    void setRotation(float yaw, float pitch);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    QMatrix4x4 aiToQMatrix(const aiMatrix4x4 &m) const;
    bool findMeshAndNode(const aiScene *scene,
                         aiNode *node,
                         const QStringList &meshNames,
                         const QMatrix4x4 &parentTransform,
                         MeshData &mesh,
                         bool &found);

    bool extractMeshFromNode(const aiScene *scene,
                             aiNode *node,
                             const QStringList &meshNames,
                             const QMatrix4x4 &parentTransform,
                             MeshData &mesh);

    void setupMesh(MeshData &mesh);
    void drawMesh(const MeshData &mesh,
                  const QMatrix4x4 &model,
                  const QMatrix4x4 &view,
                  const QMatrix4x4 &projection);
    void setMaterial(const QVector3D &baseColor,
                     const QVector3D &accentColor,
                     float metalness,
                     float shininess,
                     float accentMix);

    QVector3D findOverallMinWorld() const;
    QVector3D findOverallMaxWorld() const;
    QString currentModelPath;

    void loadTextureForMesh(MeshData &mesh);


private:
    QOpenGLShaderProgram program;

    MeshData platformMesh;
    MeshData barrelMesh;

    bool modelLoaded = false;

    float globalScale = 1.0f;


    float platformYaw = 0.0f;   // sağ-sol
    float barrelPitch = 0.0f;   // yukarı-aşağı
    float zoomDistance = 8.0f;  // kamera uzaklığı

    bool mousePressed = false;
    QPoint lastMousePos;

    QMatrix4x4 platformBaseTransform;
    QMatrix4x4 barrelRelativeTransform;   // platform'a göre barrel transformu


};

#endif // MYGLWIDGET_H
