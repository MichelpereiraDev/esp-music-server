import 'package:flutter/foundation.dart';
import 'package:shared_preferences/shared_preferences.dart';
import '../services/api_service.dart';

/// Conexão com o servidor (IP salvo, estado de login).
class SessionController extends ChangeNotifier {
  SessionController(this.api);

  final ApiService api;

  String savedIp = '10.0.0.66';
  bool connected = false;
  bool busy = false;
  String? error;

  Future<void> loadSaved() async {
    try {
      final p = await SharedPreferences.getInstance();
      savedIp = p.getString('ip') ?? savedIp;
    } catch (_) {}
    notifyListeners();
  }

  Future<bool> connect(String ip) async {
    ip = ip.trim();
    if (ip.isEmpty) {
      error = 'Preencha o IP';
      notifyListeners();
      return false;
    }
    busy = true;
    error = null;
    notifyListeners();
    api.ip = ip;
    try {
      await api.ping();
      savedIp = ip;
      try {
        final p = await SharedPreferences.getInstance();
        await p.setString('ip', ip);
      } catch (_) {}
      connected = true;
      busy = false;
      notifyListeners();
      return true;
    } catch (_) {
      error = 'Não consegui conectar em $ip';
      connected = false;
      busy = false;
      notifyListeners();
      return false;
    }
  }

  void disconnect() {
    connected = false;
    notifyListeners();
  }
}
