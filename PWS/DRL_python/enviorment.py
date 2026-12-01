import pygame
import numpy as np
import torch as T
import torch.nn.functional as F
import torch.nn as nn
import torch.optim as optim
from torch.distributions.normal import Normal
import os
from SAC_LIB.src.SAC_necesities import Agent, ActorNetwork, CriticNetwork, ValueNetwork, ReplayBuffer
from gymnasium import spaces



pygame.init()

screen = pygame.display.set_mode((640,640))

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
Jeft_AI = pygame.image.load(os.path.join(BASE_DIR, 'Sexy.png')).convert_alpha()
Jeft_AI = pygame.transform.scale(Jeft_AI, (Jeft_AI.get_width() // 5, Jeft_AI.get_height() // 5))

running = True
clock = pygame.time.Clock()

death_tim = 0
x = 250
v = 0
dt = 0.1

colision1 = False
colision2 = False

class JeftAI():
    def __init__(self, y=400, x=screen.get_width()/2, v=0):
        self.y = y
        self.x = x
        self.n1 = 0
        self.n2 = 0
        self.v = v
        self.reward = 0
        self.death_tim = 0
        self.terminated = False
        self.Jeft_AI_hitbox = pygame.Rect(self.x, self.y, Jeft_AI.get_width(), Jeft_AI.get_height())
        screen.blit(Jeft_AI, (self.x, self.y))

    def get_state(self):

        if self.x<=0:
            self.n1=0
            self.n2=self.x
        if self.x>0:
            self.n1=self.x
            self.n2=0

        return self.n1, self.n2, self.v, dt

    def move(self, action=0):

        #print(f"action: {action[0]}")
        self.v += action[0] * 40
        #print(f"V: {self.v}")

        keys = pygame.key.get_pressed()
        if keys[pygame.K_RIGHT]:
            self.v += 10
        if keys[pygame.K_LEFT]:
            self.v -= 10

        self.v *= 0.87
        #if self.v > 0 and action < 0:
        #    self.v = min(self.v**0.5, action[0] * 10)
        #if self.v < 0 and action > 0:
        #    self.v = max(-(abs(self.v)**0.5), action[0] * 10)
        
        self.x += self.v * dt


        #print(f"X: {self.x} en Y: {self.y}")
        screen.blit(Jeft_AI, (int(self.x), int(self.y)))

        return self.x, self.v, dt

    def hitbox(self, Wall, Wall2):
        self.Jeft_AI_hitbox = pygame.Rect(int(self.x), int(self.y), Jeft_AI.get_width(), Jeft_AI.get_height())

        self.collision1, self.collision2 = False, False

        if self.x < 0 or self.Jeft_AI_hitbox.colliderect(Wall):
            self.collision1 = True
        
        elif self.x > screen.get_width() or self.Jeft_AI_hitbox.colliderect(Wall2):
            self.collision2 = True



        return self.Jeft_AI_hitbox, self.collision1, self.collision2

    
    def rewarding(self, action=0):
        self.reward = (((screen.get_width() / 2) / 100) ** 2) - (((abs(self.x - (screen.get_width() / 2)) / 100) ** 2) * 5)

        if self.collision1 or self.collision2:
            self.death_tim += dt
            self.reward = -100
            #print(f"death_tim: {self.death_tim}")
            if self.death_tim > 9999:
                self.terminated = True
                self.reward -= 100
                #print("DIETH")
        else: 
            self.death_tim = 0



        if self.x < screen.get_width() / 2 and action > 0:
            self.reward += 10
        elif self.x > screen.get_width() / 2 and action < 0:
            self.reward += 10


        return self.reward, self.terminated



class Enviorment():
    def __init__(self):
        self.time = 0
        self.running = True

        agents_wanted = 100
        self.agents = []
        for wanted in range(agents_wanted):
            self.agents.append(JeftAI(y=screen.get_height()-100-75*wanted, x=np.random.randint(screen.get_width()/2-200, screen.get_width()/2+200), v=np.random.randint(-10,10)))

        self.action_space = spaces.Box(low=-1.0, high=1.0, shape=(1,), dtype=np.float32)

        self.brain = Agent(input_dims=[4], env=self, n_actions=1)
    
    def level_1(self):
        screen.fill((200,150,200))
        self.Wall = pygame.Rect(0, 0, 30, screen.get_height())
        self.Wall2 = pygame.Rect(screen.get_width() - 30, 0, 30, screen.get_height())

        pygame.draw.rect(screen, (255, 255 ,0), self.Wall)
        pygame.draw.rect(screen, (255, 255 ,0), self.Wall2)

    def gather_DATA(self):
        for Jeeft in self.agents:
            if Jeeft.terminated == False:
                Jeeft.state = Jeeft.get_state()
                Jeeft.action = self.brain.choose_action(Jeeft.state)

                Jeeft.move(Jeeft.action)
            
                Jeeft.next_state = Jeeft.get_state()
                Jeeft.hitbox(self.Wall, self.Wall2)
                Jeeft.reward, Jeeft.done = Jeeft.rewarding(Jeeft.action)

                self.brain.remember(Jeeft.state, Jeeft.action, Jeeft.reward, Jeeft.next_state, Jeeft.done)

        #print(f"State: {self.agents[0].state}, A: {self.agents[0].action}, R: {self.agents[0].reward}")
        self.brain.learn()
        keys = pygame.key.get_pressed()
        if keys[pygame.K_s]:
            self.brain.save_model()
        if keys[pygame.K_l]:
            self.brain.load_models()

    def run_level(self):

        global dt
        dt = clock.tick(60) / 1000
        dt = max(0.001, min(0.1, dt))

        self.level_1()
        self.gather_DATA()

        pygame.display.flip()

        self.time += dt
        #print(self.time)

        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                self.running = False
        return self.running



env = Enviorment()

while running:
    
    running = env.run_level()





pygame.quit()

