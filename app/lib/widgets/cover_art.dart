import 'package:flutter/material.dart';

/// Capa: imagem do servidor (cover.jpg / arte do MP3) com fallback para um
/// gradiente gerado a partir do nome do álbum.
class CoverArt extends StatelessWidget {
  const CoverArt({
    super.key,
    required this.seed,
    this.size,
    this.radius = 8,
    this.imageUrl,
    this.cacheWidth = 300,
  });

  final String seed;
  final double? size;
  final double radius;
  final String? imageUrl;
  final int cacheWidth;

  // URLs que o servidor respondeu "sem capa": não pedir de novo a cada rolagem
  static final Set<String> _missing = {};

  @override
  Widget build(BuildContext context) {
    var h = 0;
    for (final c in seed.codeUnits) {
      h = (h * 31 + c) & 0x7fffffff;
    }
    final hue = (h % 360).toDouble();
    final c1 = HSLColor.fromAHSL(1, hue, 0.55, 0.38).toColor();
    final c2 = HSLColor.fromAHSL(1, (hue + 40) % 360, 0.55, 0.22).toColor();
    final String? url = imageUrl;
    final bool showImage = url != null && !_missing.contains(url);

    final box = DecoratedBox(
      decoration: BoxDecoration(
        borderRadius: BorderRadius.circular(radius),
        gradient: LinearGradient(
          begin: Alignment.topLeft,
          end: Alignment.bottomRight,
          colors: [c1, c2],
        ),
      ),
      child: Stack(
        fit: StackFit.expand,
        children: [
          LayoutBuilder(
            builder: (_, c) {
              final s = c.biggest.shortestSide;
              return Center(
                child: Icon(Icons.music_note_rounded,
                    color: Colors.white.withValues(alpha: 0.85),
                    size: s.isFinite ? s * 0.42 : 24),
              );
            },
          ),
          if (showImage)
            ClipRRect(
              borderRadius: BorderRadius.circular(radius),
              child: Image.network(
                url!,
                fit: BoxFit.cover,
                cacheWidth: cacheWidth,
                gaplessPlayback: true,
                errorBuilder: (_, __, ___) {
                  _missing.add(url!);
                  return const SizedBox.shrink();
                },
              ),
            ),
        ],
      ),
    );

    if (size == null) return box;
    return SizedBox(width: size, height: size, child: box);
  }
}
