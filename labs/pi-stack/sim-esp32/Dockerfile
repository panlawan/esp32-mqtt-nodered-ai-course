FROM node:24-alpine
WORKDIR /app
RUN npm install --no-audit --no-fund mqtt@5
COPY sim.js .
CMD ["node", "sim.js"]
