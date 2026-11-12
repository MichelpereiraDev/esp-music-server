class Playlist {
  Playlist({required this.name, List<String>? paths}) : paths = paths ?? [];

  String name;
  final List<String> paths; // caminhos das faixas no SD

  Map<String, dynamic> toJson() => {'name': name, 'paths': paths};

  factory Playlist.fromJson(Map<String, dynamic> j) => Playlist(
        name: (j['name'] ?? '') as String,
        paths: ((j['paths'] ?? const []) as List).map((e) => e as String).toList(),
      );
}
