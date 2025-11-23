# RSA (classic)
ssh-keygen -t rsa -b 2048 -f ssh_host_rsa_key

# ED25519 (modern, fast, secure)
ssh-keygen -t ed25519 -f ssh_host_ed25519_key

# ECDSA (optional, curve-based)
ssh-keygen -t ecdsa -b 256 -f ssh_host_ecdsa_key

