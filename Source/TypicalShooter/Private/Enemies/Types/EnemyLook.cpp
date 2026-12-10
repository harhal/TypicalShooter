#include "Enemies/Types/EnemyLook.h"

bool FEnemyLookPart::Contains(const FVector& Point, const float Margin) const
{
	const FVector Local = Rotation.UnrotateVector(Point - Location).GetAbs();
	const FVector Half = 0.5f * Size + FVector(Margin);
	return Local.X <= Half.X && Local.Y <= Half.Y && Local.Z <= Half.Z;
}

namespace EnemyLooks
{
	const FName WingsFolded(TEXT("WingsFolded"));
	const FName WingsOpen(TEXT("WingsOpen"));
	const FName Tank(TEXT("Tank"));

	namespace
	{
		FEnemyLookPart Part(const EEnemyLookShape Shape, const FVector& Location, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator)
		{
			FEnemyLookPart Result;
			Result.Shape = Shape;
			Result.Location = Location;
			Result.Size = Size;
			Result.Rotation = Rotation;
			return Result;
		}

		FEnemyLookPart Body(const EEnemyLookShape Shape, const FVector& Location, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator)
		{
			return Part(Shape, Location, Size, Rotation);
		}

		FEnemyLookPart Light(const EEnemyLookShape Shape, const FVector& Location, const FVector& Size, const float Glow,
			const FRotator& Rotation = FRotator::ZeroRotator)
		{
			FEnemyLookPart Result = Part(Shape, Location, Size, Rotation);
			Result.bAccent = true;
			Result.Glow = Glow;
			return Result;
		}

		FEnemyLookPart InGroup(FEnemyLookPart Part, const FName Group)
		{
			Part.Group = Group;
			return Part;
		}

		FEnemyLook Make(const FLinearColor& Accent, TArray<FEnemyLookPart> Parts)
		{
			FEnemyLook Look;
			Look.Accent = Accent;
			Look.Parts = MoveTemp(Parts);
			return Look;
		}

		/** Two legs of a standing humanoid (capsule half height 88). */
		void AddLegs(TArray<FEnemyLookPart>& Parts, const float Width, const float Gap)
		{
			Parts.Add(Body(EEnemyLookShape::Cube, FVector(0.f, -Gap, -50.f), FVector(Width, Width, 76.f)));
			Parts.Add(Body(EEnemyLookShape::Cube, FVector(0.f, Gap, -50.f), FVector(Width, Width, 76.f)));
		}

		constexpr EEnemyLookShape Cube = EEnemyLookShape::Cube;
		constexpr EEnemyLookShape Cylinder = EEnemyLookShape::Cylinder;
		constexpr EEnemyLookShape Sphere = EEnemyLookShape::Sphere;
		constexpr EEnemyLookShape Cone = EEnemyLookShape::Cone;
	}

	FEnemyLook Shooter()
	{
		// Red: the plain soldier.
		return Make(FLinearColor(1.f, 0.04f, 0.03f), {
			Light(Cube, FVector(15.f, 0.f, 72.f), FVector(4.f, 18.f, 5.f), 3.f),
			Light(Cube, FVector(0.f, -22.f, 52.f), FVector(8.f, 8.f, 4.f), 2.f),
			Light(Cube, FVector(0.f, 22.f, 52.f), FVector(8.f, 8.f, 4.f), 2.f),
		});
	}

	FEnemyLook CyberDog()
	{
		// Magenta, low and long; capsule 40 x 45, head weak spot at (24, 0, 25).
		TArray<FEnemyLookPart> Parts = {
			Body(Cube, FVector(-8.f, 0.f, 0.f), FVector(92.f, 34.f, 30.f)),
			Body(Cube, FVector(30.f, 0.f, 25.f), FVector(34.f, 28.f, 26.f)),
			Body(Cube, FVector(52.f, 0.f, 15.f), FVector(18.f, 18.f, 10.f)),
			Light(Cube, FVector(47.f, 0.f, 31.f), FVector(2.f, 20.f, 5.f), 4.f),
			Light(Cube, FVector(-10.f, 0.f, 16.f), FVector(70.f, 6.f, 3.f), 2.f),
			Body(Cone, FVector(-60.f, 0.f, 12.f), FVector(8.f, 8.f, 30.f), FRotator(-60.f, 0.f, 0.f)),
		};
		for (const float X : {-38.f, 22.f})
		{
			for (const float Y : {-13.f, 13.f})
			{
				Parts.Add(Body(Cube, FVector(X, Y, -30.f), FVector(10.f, 10.f, 30.f)));
			}
		}
		return Make(FLinearColor(1.f, 0.04f, 0.6f), MoveTemp(Parts));
	}

	FEnemyLook ImpDrone()
	{
		// Amber, small and horned; capsule 30 x 30, the tank core in the middle.
		return Make(FLinearColor(1.f, 0.42f, 0.02f), {
			InGroup(Light(Cylinder, FVector::ZeroVector, FVector(30.f, 30.f, 36.f), 2.f), Tank),
			Body(Cube, FVector(0.f, 0.f, -20.f), FVector(44.f, 32.f, 8.f)),
			Body(Cube, FVector(0.f, 0.f, 20.f), FVector(32.f, 26.f, 6.f)),
			Body(Cone, FVector(6.f, -10.f, 30.f), FVector(8.f, 8.f, 16.f)),
			Body(Cone, FVector(6.f, 10.f, 30.f), FVector(8.f, 8.f, 16.f)),
			Light(Cube, FVector(17.f, 0.f, 8.f), FVector(4.f, 20.f, 4.f), 4.f),
			InGroup(Body(Cube, FVector(-6.f, -20.f, 4.f), FVector(30.f, 6.f, 30.f)), WingsFolded),
			InGroup(Body(Cube, FVector(-6.f, 20.f, 4.f), FVector(30.f, 6.f, 30.f)), WingsFolded),
			InGroup(Body(Cube, FVector(-4.f, -42.f, 10.f), FVector(34.f, 50.f, 4.f), FRotator(0.f, 0.f, -15.f)), WingsOpen),
			InGroup(Body(Cube, FVector(-4.f, 42.f, 10.f), FVector(34.f, 50.f, 4.f), FRotator(0.f, 0.f, 15.f)), WingsOpen),
		});
	}

	FEnemyLook Caster()
	{
		// Blue-violet robe with glowing hands; head weak spot at (0, 0, 70).
		return Make(FLinearColor(0.15f, 0.3f, 1.f), {
			Body(Cone, FVector(0.f, 0.f, -14.f), FVector(64.f, 64.f, 148.f)),
			Body(Sphere, FVector(0.f, 0.f, 70.f), FVector(32.f)),
			Light(Cube, FVector(15.f, 0.f, 72.f), FVector(4.f, 16.f, 4.f), 3.f),
			Light(Sphere, FVector(22.f, -30.f, 20.f), FVector(14.f), 4.f),
			Light(Sphere, FVector(22.f, 30.f, 20.f), FVector(14.f), 4.f),
			Body(Cone, FVector(0.f, 0.f, 92.f), FVector(20.f, 20.f, 24.f)),
		});
	}

	FEnemyLook Hacker()
	{
		// Green, boxy, a backpack antenna; head at (0, 0, 70), antenna core at (-16, 0, 45).
		TArray<FEnemyLookPart> Parts = {
			Body(Cube, FVector(0.f, 0.f, 22.f), FVector(32.f, 42.f, 56.f)),
			Body(Cube, FVector(0.f, 0.f, 70.f), FVector(26.f, 24.f, 28.f)),
			Light(Cube, FVector(14.f, 0.f, 72.f), FVector(3.f, 20.f, 5.f), 3.f),
			Body(Cube, FVector(-24.f, 0.f, 30.f), FVector(14.f, 30.f, 40.f)),
			Light(Sphere, FVector(-16.f, 0.f, 45.f), FVector(22.f), 3.f),
			Light(Cylinder, FVector(-26.f, 0.f, 80.f), FVector(4.f, 4.f, 50.f), 2.f),
		};
		AddLegs(Parts, 16.f, 11.f);
		return Make(FLinearColor(0.15f, 1.f, 0.12f), MoveTemp(Parts));
	}

	FEnemyLook Buffer()
	{
		// Gold, bulky with a chest emitter (core at (20, 0, 20)) and shoulder pylons.
		TArray<FEnemyLookPart> Parts = {
			Body(Cube, FVector(0.f, 0.f, 18.f), FVector(40.f, 58.f, 66.f)),
			Body(Cube, FVector(0.f, 0.f, 66.f), FVector(22.f, 22.f, 24.f)),
			Light(Cylinder, FVector(22.f, 0.f, 20.f), FVector(28.f, 28.f, 10.f), 4.f, FRotator(90.f, 0.f, 0.f)),
			Light(Cube, FVector(0.f, -30.f, 62.f), FVector(8.f, 8.f, 30.f), 2.f),
			Light(Cube, FVector(0.f, 30.f, 62.f), FVector(8.f, 8.f, 30.f), 2.f),
		};
		AddLegs(Parts, 20.f, 14.f);
		return Make(FLinearColor(1.f, 0.78f, 0.08f), MoveTemp(Parts));
	}

	FEnemyLook Summoner()
	{
		// Purple, tall and horned, a staff with an orb and a rune ring; head at (0, 0, 70).
		return Make(FLinearColor(0.7f, 0.04f, 1.f), {
			Body(Cylinder, FVector(0.f, 0.f, -10.f), FVector(48.f, 48.f, 156.f)),
			Body(Sphere, FVector(0.f, 0.f, 72.f), FVector(30.f)),
			Body(Cone, FVector(0.f, -12.f, 92.f), FVector(8.f, 8.f, 26.f), FRotator(0.f, 0.f, -20.f)),
			Body(Cone, FVector(0.f, 12.f, 92.f), FVector(8.f, 8.f, 26.f), FRotator(0.f, 0.f, 20.f)),
			Light(Cube, FVector(14.f, 0.f, 74.f), FVector(4.f, 14.f, 4.f), 3.f),
			Body(Cylinder, FVector(30.f, 24.f, 0.f), FVector(5.f, 5.f, 176.f)),
			Light(Sphere, FVector(30.f, 24.f, 94.f), FVector(18.f), 5.f),
			Light(Cylinder, FVector(0.f, 0.f, 10.f), FVector(54.f, 54.f, 4.f), 2.f),
		});
	}

	float Hue(const FLinearColor& Color)
	{
		return Color.LinearRGBToHSV().R;
	}

	float HueDistance(const float A, const float B)
	{
		const float Delta = FMath::Fmod(FMath::Abs(A - B), 360.f);
		return Delta > 180.f ? 360.f - Delta : Delta;
	}
}
