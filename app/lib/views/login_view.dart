import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../theme.dart';

class LoginView extends StatefulWidget {
  const LoginView({super.key});
  @override
  State<LoginView> createState() => _LoginViewState();
}

class _LoginViewState extends State<LoginView> {
  late final TextEditingController _ip;

  @override
  void initState() {
    super.initState();
    _ip = TextEditingController(text: AppScope.of(context).session.savedIp);
  }

  @override
  void dispose() {
    _ip.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final session = AppScope.of(context).session;
    return Scaffold(
      body: SafeArea(
        child: Center(
          child: SingleChildScrollView(
            padding: const EdgeInsets.all(32),
            child: ConstrainedBox(
              constraints: const BoxConstraints(maxWidth: 400),
              child: ListenableBuilder(
                listenable: session,
                builder: (context, _) => Column(
                  mainAxisSize: MainAxisSize.min,
                  children: [
                    Container(
                      width: 88,
                      height: 88,
                      decoration: BoxDecoration(
                        color: AppColors.accent,
                        borderRadius: BorderRadius.circular(22),
                      ),
                      child: const Icon(Icons.music_note_rounded,
                          size: 52, color: Colors.white),
                    ),
                    const SizedBox(height: 16),
                    const Text('ESP Music',
                        style: TextStyle(
                            fontSize: 28, fontWeight: FontWeight.bold)),
                    const SizedBox(height: 6),
                    const Text('Conecte ao seu servidor',
                        style: TextStyle(color: AppColors.textDim)),
                    const SizedBox(height: 36),
                    TextField(
                      controller: _ip,
                      keyboardType: TextInputType.url,
                      onSubmitted: (_) => session.connect(_ip.text),
                      decoration: InputDecoration(
                        labelText: 'IP do servidor',
                        prefixIcon: const Icon(Icons.wifi),
                        filled: true,
                        fillColor: AppColors.surface,
                        border: OutlineInputBorder(
                          borderRadius: BorderRadius.circular(12),
                          borderSide: BorderSide.none,
                        ),
                      ),
                    ),
                    if (session.error != null) ...[
                      const SizedBox(height: 12),
                      Text(session.error!,
                          style: const TextStyle(color: Colors.redAccent)),
                    ],
                    const SizedBox(height: 24),
                    SizedBox(
                      width: double.infinity,
                      height: 50,
                      child: FilledButton(
                        onPressed:
                            session.busy ? null : () => session.connect(_ip.text),
                        child: session.busy
                            ? const SizedBox(
                                width: 20,
                                height: 20,
                                child: CircularProgressIndicator(strokeWidth: 2))
                            : const Text('Conectar'),
                      ),
                    ),
                  ],
                ),
              ),
            ),
          ),
        ),
      ),
    );
  }
}
