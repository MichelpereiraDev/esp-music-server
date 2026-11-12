class Track {
  final String name; // nome vindo do servidor
  final String path; // /musicas/Pasta/arquivo.mp3
  final String size;
  final int bytes;

  const Track({
    required this.name,
    required this.path,
    required this.size,
    required this.bytes,
  });

  factory Track.fromJson(Map<String, dynamic> j) => Track(
        name: (j['name'] ?? '') as String,
        path: (j['path'] ?? '') as String,
        size: (j['size'] ?? '') as String,
        bytes: (j['bytes'] as num?)?.toInt() ?? 0,
      );

  /// Título limpo (sem sufixos de sites de download)
  String get title {
    var t = name;
    for (final junk in const [' spotdown.org', '(youtube)']) {
      t = t.replaceAll(junk, '');
    }
    t = t.replaceAll(RegExp(r'\s+'), ' ').trim();
    return t.isEmpty ? name : t;
  }

  /// Álbum = pasta logo abaixo de /musicas
  String get album {
    final parts = path.split('/'); // ['', 'musicas', 'Pasta', 'arquivo']
    return parts.length > 3 ? parts[2] : 'Músicas soltas';
  }

  /// Pasta do álbum (/musicas/Pasta) ou null se a faixa está solta em /musicas
  String? get albumDir {
    final parts = path.split('/');
    return parts.length > 3 ? '/${parts[1]}/${parts[2]}' : null;
  }

  String get format {
    final i = path.lastIndexOf('.');
    return i < 0 ? '' : path.substring(i + 1).toUpperCase();
  }
}
