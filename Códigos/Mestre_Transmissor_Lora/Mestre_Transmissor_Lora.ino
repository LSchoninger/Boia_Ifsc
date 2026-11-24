void setup() {
  Serial.begin(9600);
  Serial2.begin(9600);
  
  // A NOSSA CORREÇÃO DO VAZAMENTO DE 5V CONTINUA AQUI!
  pinMode(17, INPUT);
  digitalWrite(17, LOW);

  Serial.println("MEGA Iniciado: Transmissor Ativo!");
}

void loop() {
  // Envia a mensagem pelo ar
  String pacote = "TESTE DO MEGA: " + String(millis());
  Serial2.println(pacote);
  
  // Mostra no monitor serial do próprio Mega o que está a ser enviado
  Serial.println("Enviei: " + pacote);
  
  // Espera 2 segundos
  delay(2000); 
}