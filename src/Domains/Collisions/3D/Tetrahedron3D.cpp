#include "Domains/Collisions/3D/Polyhedron3D.h"

#include <cmath>
#include <iostream>

float Tetrahedron3D::Determinant(const Vector3f& a, const Vector3f& b, const Vector3f& c, const Vector3f& d) const
{
    Vector3f ab = b - a;
    Vector3f ac = c - a;
    Vector3f ad = d - a;
    
    return ab.Dot(ac.Cross(ad));
}

bool Tetrahedron3D::ContainsPoint(const Vector3f& point, Transform3D* transform) const {
    Vector3f p1 = vertices[0].GetGlobalPoint(transform);
    Vector3f p2 = vertices[1].GetGlobalPoint(transform);
    Vector3f p3 = vertices[2].GetGlobalPoint(transform);
    Vector3f p4 = vertices[3].GetGlobalPoint(transform);

    float d1 = Determinant(point, p2, p3, p4);
    float d2 = Determinant(p1, point, p3, p4);
    float d3 = Determinant(p1, p2, point, p4);
    float d4 = Determinant(p1, p2, p3, point);
    
    float epsilon = 0.0001f;
    
    return (d1 > -epsilon && d2 > -epsilon && d3 > -epsilon && d4 > -epsilon) ||
            (d1 < epsilon && d2 < epsilon && d3 < epsilon && d4 < epsilon);
}

float Tetrahedron3D::CalculateVolume(Transform3D* transform) const {
    Vector3f ab = vertices[1].GetGlobalPoint(transform) - vertices[0].GetGlobalPoint(transform);
    Vector3f ac = vertices[2].GetGlobalPoint(transform) - vertices[0].GetGlobalPoint(transform);
    Vector3f ad = vertices[3].GetGlobalPoint(transform) - vertices[0].GetGlobalPoint(transform);
    
    float volume = std::abs(ad.Dot(ab.Cross(ac))) / 6.0f;
    
    return volume;
}