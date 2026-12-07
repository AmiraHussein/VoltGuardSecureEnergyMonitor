# OpenSSL OTA artifact integrity demonstration

This demonstrates signing and verification for the evidence pack; the ESP32 bootloader does not enforce this signature. Run in a private working directory and do not distribute the private key.

```sh
openssl genpkey -algorithm RSA -pkeyopt rsa_keygen_bits:3072 -out signing-private.pem
openssl pkey -in signing-private.pem -pubout -out signing-public.pem
openssl dgst -sha256 -sign signing-private.pem -out firmware.sig firmware.bin
openssl dgst -sha256 -verify signing-public.pem -signature firmware.sig firmware.bin
cp firmware.bin firmware-tampered.bin
# Change one byte with a hex editor, preserving a separate copy for evidence.
openssl dgst -sha256 -verify signing-public.pem -signature firmware.sig firmware-tampered.bin
openssl genpkey -algorithm RSA -pkeyopt rsa_keygen_bits:3072 -out other-private.pem
openssl pkey -in other-private.pem -pubout -out other-public.pem
openssl dgst -sha256 -verify other-public.pem -signature firmware.sig firmware.bin
```

Expected: original says `Verified OK`; tampered and wrong-key checks say `Verification failure` and return nonzero. Store only sanitized command output and public key with the evidence; securely delete private test keys after the exercise.
